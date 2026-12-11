#include "hamd/net/wifi.hpp"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <string_view>

#include "esp_check.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif_sntp.h"
#include "esp_random.h"
#include "esp_wifi.h"
#include "hamd/net/portal_codec.hpp"
#include "nvs.h"
#include "portal_server.hpp"

ESP_EVENT_DEFINE_BASE(HAMD_WIFI_EVENT);

namespace hamd::net {

namespace {

constexpr const char* kTag = "wifi";
constexpr const char* kNvsNamespace = "wifi";
constexpr const char* kNtpServer = "pool.ntp.org";

constexpr int64_t kSecondUs = 1000 * 1000;
constexpr int64_t kSetupOpenUs = 5 * 60 * kSecondUs;  // hotspot closes by itself
constexpr int64_t kAfterJoinUs = 4 * kSecondUs;       // time to read "Connected"
constexpr int64_t kJoinTimeoutUs = 25 * kSecondUs;
constexpr int64_t kRetryMinUs = 5 * kSecondUs;
constexpr int64_t kRetryMaxUs = 5 * 60 * kSecondUs;
constexpr int kJoinAttempts = 3;
constexpr uint8_t kHotspotClients = 2;

enum Command : int32_t {
    kCmdOpenSetup,
    kCmdCloseSetup,
    kCmdJoin,
    kCmdReconnect,
    kCmdJoinTimeout,
    kCmdSuspend,
    kCmdResume
};
enum Timer : std::size_t { kTimerSetup, kTimerJoin, kTimerRetry };
constexpr std::array<Command, 3> kTimerCommand{kCmdCloseSetup, kCmdJoinTimeout, kCmdReconnect};

Wifi* g_self = nullptr;  // for the SNTP callback, which has no context pointer

void post(Command cmd, const void* data = nullptr, std::size_t size = 0) {
    const esp_err_t err = esp_event_post(HAMD_WIFI_EVENT, cmd, data, size, 0);
    if (err != ESP_OK) {
        ESP_LOGW(kTag, "command %d dropped: %s", static_cast<int>(cmd), esp_err_to_name(err));
    }
}

void onTimer(void* arg) {
    post(static_cast<Command>(reinterpret_cast<intptr_t>(arg)));  // NOLINT(performance-no-int-to-ptr)
}

template <std::size_t N>
void copyText(std::array<char, N>& dst, std::string_view src) {
    const std::size_t n = std::min(src.size(), N - 1);
    std::memcpy(dst.data(), src.data(), n);
    dst[n] = '\0';
}

template <std::size_t N>
std::string_view text(const std::array<char, N>& a) {
    return {a.data(), strnlen(a.data(), N)};
}

void applyTimeZone(const char* tz) {
    setenv("TZ", tz, 1);
    tzset();
}

JoinError joinErrorFor(uint8_t reason) {
    switch (reason) {
        case WIFI_REASON_AUTH_FAIL:
        case WIFI_REASON_AUTH_EXPIRE:
        case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_HANDSHAKE_TIMEOUT:
        case WIFI_REASON_MIC_FAILURE:
            return JoinError::Password;
        case WIFI_REASON_NO_AP_FOUND:
        case WIFI_REASON_NO_AP_FOUND_W_COMPATIBLE_SECURITY:
        case WIFI_REASON_NO_AP_FOUND_IN_AUTHMODE_THRESHOLD:
        case WIFI_REASON_NO_AP_FOUND_IN_RSSI_THRESHOLD:
            return JoinError::NotFound;
        default:
            return JoinError::Other;
    }
}

}  // namespace

Wifi::Wifi(StateStore& state) : state_(state) {}

esp_err_t Wifi::start() {
    g_self = this;
    ESP_RETURN_ON_ERROR(esp_netif_init(), kTag, "netif");
    const esp_err_t loop = esp_event_loop_create_default();
    if (loop != ESP_OK && loop != ESP_ERR_INVALID_STATE) {
        return loop;
    }
    sta_ = esp_netif_create_default_wifi_sta();
    ap_ = esp_netif_create_default_wifi_ap();

    const wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_RETURN_ON_ERROR(esp_wifi_init(&cfg), kTag, "init");
    // Credentials live in our own (encrypted) NVS namespace, not the driver's.
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), kTag, "storage");

    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, onEvent, this), kTag, "evt");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, onEvent, this), kTag, "evt");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(HAMD_WIFI_EVENT, ESP_EVENT_ANY_ID, onEvent, this), kTag, "evt");

    static PortalServer portal;
    portal_ = &portal;

    for (std::size_t i = 0; i < timers_.size(); ++i) {
        const esp_timer_create_args_t args{
            .callback = onTimer,
            .arg =
                reinterpret_cast<void*>(static_cast<intptr_t>(kTimerCommand[i])),  // NOLINT(performance-no-int-to-ptr)
            .dispatch_method = ESP_TIMER_TASK,
            .name = "wifi",
            .skip_unhandled_events = true,
        };
        ESP_RETURN_ON_ERROR(esp_timer_create(&args, &timers_[i]), kTag, "timer");
    }

    haveSaved_ = load();
    if (haveSaved_ && saved_.tz[0] != '\0') {
        applyTimeZone(saved_.tz.data());  // otherwise Zigbee provides the offset
    }
    if (haveSaved_) {
        ESP_LOGI(kTag, "saved network \"%s\"", saved_.ssid.data());
        state_.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Connecting));
        useNetwork(saved_);
        ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), kTag, "mode");
        ESP_RETURN_ON_ERROR(esp_wifi_start(), kTag, "start");
        running_ = true;
    } else {
        ESP_LOGI(kTag, "no network saved; long-press the screen to set one up");
        state_.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Unconfigured));
    }
    return ESP_OK;
}

// ---- WifiControl (UI task): hand over to the event task

void Wifi::suspend() {
    post(kCmdSuspend);
}

void Wifi::resume() {
    post(kCmdResume);
}

void Wifi::openSetup() {
    post(kCmdOpenSetup);
}

void Wifi::closeSetup() {
    post(kCmdCloseSetup);
}

SetupInfo Wifi::setupInfo() const {
    const std::lock_guard<std::mutex> lock(infoMutex_);
    SetupInfo info = info_;
    const int64_t left = setupDeadlineUs_.load() - esp_timer_get_time();
    info.secondsLeft = left > 0 ? static_cast<uint32_t>(left / kSecondUs) : 0;
    return info;
}

void Wifi::requestJoin(const Credentials& creds) {
    post(kCmdJoin, &creds, sizeof creds);
}

WifiSetup Wifi::setupState() const {
    return static_cast<WifiSetup>(state_.get(StateKey::WifiSetup));
}

// ---- Event task

void Wifi::onEvent(void* self, esp_event_base_t base, int32_t id, void* data) {
    auto* wifi = static_cast<Wifi*>(self);
    if (base == HAMD_WIFI_EVENT) {
        wifi->handleCommand(id, data);
    } else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        wifi->onConnected();
    } else if (base == WIFI_EVENT) {
        wifi->handleWifi(id, data);
    }
}

void Wifi::handleWifi(int32_t id, void* data) {
    switch (id) {
        case WIFI_EVENT_STA_START:
            if (haveSaved_) {
                esp_wifi_connect();
            }
            break;
        case WIFI_EVENT_STA_DISCONNECTED:
            onDisconnected(static_cast<const wifi_event_sta_disconnected_t*>(data)->reason);
            break;
        default:
            break;
    }
}

void Wifi::handleCommand(int32_t id, void* data) {
    switch (id) {
        case kCmdOpenSetup:
            doOpenSetup();
            break;
        case kCmdCloseSetup:
            doCloseSetup();
            break;
        case kCmdJoin:
            doJoin(*static_cast<const Credentials*>(data));
            break;
        case kCmdReconnect:
            if (haveSaved_ && setupState() != WifiSetup::Joining) {
                esp_wifi_connect();
            }
            break;
        case kCmdSuspend:
            doSuspend();
            break;
        case kCmdResume:
            doResume();
            break;
        case kCmdJoinTimeout:
            if (setupState() == WifiSetup::Joining) {
                failJoin(JoinError::Timeout);
            }
            break;
        default:
            break;
    }
}

void Wifi::doSuspend() {
    if (suspended_) {
        return;
    }
    suspended_ = true;
    esp_timer_stop(timers_[kTimerRetry]);
    if (haveSaved_) {
        state_.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Standby));
    }
    if (!setupOpen_ && running_) {
        esp_wifi_disconnect();
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_stop());
        running_ = false;
        ESP_LOGI(kTag, "standby: Zigbee provides the time");
    }
}

void Wifi::doResume() {
    if (!suspended_) {
        return;
    }
    suspended_ = false;
    if (haveSaved_ && !running_) {
        ESP_LOGI(kTag, "back on: no time over Zigbee");
        state_.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Connecting));
        retries_ = 0;
        useNetwork(saved_);
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_set_mode(WIFI_MODE_STA));
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_start());
        running_ = true;
    }
}

void Wifi::doOpenSetup() {
    if (setupOpen_) {
        extendSetup(kSetupOpenUs);  // long-press again: more time
        return;
    }

    std::array<uint8_t, 6> mac{};
    esp_read_mac(mac.data(), ESP_MAC_WIFI_SOFTAP);
    std::array<uint8_t, 8> random{};
    esp_fill_random(random.data(), random.size());
    {
        const std::lock_guard<std::mutex> lock(infoMutex_);
        info_ = SetupInfo{};
        copyText(info_.hotspot, hotspotName(mac).data());
        copyText(info_.password, hotspotPassword(random).data());
        TextBuffer qr(info_.qr);
        wifiQrPayload(text(info_.hotspot), text(info_.password), qr);
    }

    wifi_config_t ap{};
    const std::string_view name = text(info_.hotspot);
    const std::string_view pw = text(info_.password);
    std::memcpy(ap.ap.ssid, name.data(), name.size());
    std::memcpy(ap.ap.password, pw.data(), pw.size());
    ap.ap.ssid_len = static_cast<uint8_t>(name.size());
    ap.ap.channel = 1;  // follows the home network's channel while connected
    ap.ap.authmode = WIFI_AUTH_WPA2_PSK;
    ap.ap.max_connection = kHotspotClients;

    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_set_mode(WIFI_MODE_APSTA));
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_set_config(WIFI_IF_AP, &ap));
    if (!running_) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_start());
        running_ = true;
    }
    if (!portal_->start(*this)) {
        ESP_LOGE(kTag, "setup page did not start");
    }
    setupOpen_ = true;
    joinError_ = JoinError::None;
    extendSetup(kSetupOpenUs);
    setSetup(WifiSetup::Open);
    ESP_LOGI(kTag, "setup hotspot \"%s\" open", info_.hotspot.data());
}

void Wifi::doCloseSetup() {
    if (!setupOpen_) {
        return;
    }
    portal_->stop();
    esp_timer_stop(timers_[kTimerSetup]);
    esp_timer_stop(timers_[kTimerJoin]);
    setupOpen_ = false;
    setupDeadlineUs_ = 0;

    if (setupState() == WifiSetup::Joining && haveSaved_) {
        useNetwork(saved_);  // abandoned mid-test: back to the saved network
        esp_wifi_disconnect();
        esp_wifi_connect();
    }
    if (haveSaved_ && !suspended_) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_set_mode(WIFI_MODE_STA));
    } else {
        ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_stop());
        running_ = false;
        if (haveSaved_) {
            state_.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Standby));
        }
    }
    {
        const std::lock_guard<std::mutex> lock(infoMutex_);
        info_ = SetupInfo{};
    }
    setSetup(WifiSetup::Off);
    ESP_LOGI(kTag, "setup hotspot closed");
}

void Wifi::doJoin(const Credentials& creds) {
    const WifiSetup now = setupState();
    if (!setupOpen_ || (now != WifiSetup::Open && now != WifiSetup::Failed)) {
        return;
    }
    pending_ = creds;
    joinTries_ = 0;
    joinError_ = JoinError::None;
    {
        const std::lock_guard<std::mutex> lock(infoMutex_);
        info_.joining = creds.ssid;
    }
    setSetup(WifiSetup::Joining);
    esp_timer_stop(timers_[kTimerRetry]);
    esp_wifi_disconnect();
    useNetwork(pending_);
    esp_wifi_connect();
    esp_timer_stop(timers_[kTimerJoin]);
    esp_timer_start_once(timers_[kTimerJoin], kJoinTimeoutUs);
    extendSetup(kJoinTimeoutUs + kSetupOpenUs / 2);
    ESP_LOGI(kTag, "testing \"%s\"", pending_.ssid.data());
}

void Wifi::onConnected() {
    retries_ = 0;
    state_.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Connected));
    startSntp();

    if (setupState() == WifiSetup::Joining) {
        esp_timer_stop(timers_[kTimerJoin]);
        saved_ = pending_;
        haveSaved_ = true;
        save();
        if (saved_.tz[0] != '\0') {
            applyTimeZone(saved_.tz.data());
        }
        setSetup(WifiSetup::Joined);
        // Close the hotspot after a moment, so the phone and screen can say so.
        esp_timer_stop(timers_[kTimerSetup]);
        esp_timer_start_once(timers_[kTimerSetup], kAfterJoinUs);
        setupDeadlineUs_ = esp_timer_get_time() + kAfterJoinUs;
        ESP_LOGI(kTag, "\"%s\" works and is saved", saved_.ssid.data());
    }
}

void Wifi::onDisconnected(uint8_t reason) {
    if (setupState() == WifiSetup::Joining) {
        if (reason == WIFI_REASON_ASSOC_LEAVE) {
            return;  // our own disconnect from the previous network
        }
        if (++joinTries_ < kJoinAttempts) {
            esp_wifi_connect();
        } else {
            failJoin(joinErrorFor(reason));
        }
        return;
    }
    if (haveSaved_ && !suspended_) {
        ESP_LOGI(kTag, "disconnected (reason %u)", reason);
        state_.set(StateKey::WifiStatus, static_cast<int32_t>(WifiStatus::Offline));
        scheduleReconnect();
    }
}

void Wifi::failJoin(JoinError error) {
    esp_timer_stop(timers_[kTimerJoin]);
    joinError_ = error;
    setSetup(WifiSetup::Failed);
    ESP_LOGW(kTag, "\"%s\" did not work (%d)", pending_.ssid.data(), static_cast<int>(error));
    esp_wifi_disconnect();
    if (haveSaved_) {
        useNetwork(saved_);
        esp_wifi_connect();
    }
}

void Wifi::useNetwork(const Credentials& creds) {
    wifi_config_t sta{};
    std::memcpy(sta.sta.ssid, creds.ssid.data(), strnlen(creds.ssid.data(), sizeof sta.sta.ssid));
    std::memcpy(sta.sta.password, creds.pass.data(), strnlen(creds.pass.data(), sizeof sta.sta.password));
    sta.sta.threshold.authmode = creds.pass[0] == '\0' ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;
    sta.sta.pmf_cfg.capable = true;
    sta.sta.sae_pwe_h2e = WPA3_SAE_PWE_BOTH;
    sta.sta.scan_method = WIFI_ALL_CHANNEL_SCAN;
    sta.sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    ESP_ERROR_CHECK_WITHOUT_ABORT(esp_wifi_set_config(WIFI_IF_STA, &sta));
}

void Wifi::scheduleReconnect() {
    const int shift = std::min(retries_++, 6);
    const int64_t delay = std::min(kRetryMinUs << shift, kRetryMaxUs);
    esp_timer_stop(timers_[kTimerRetry]);
    esp_timer_start_once(timers_[kTimerRetry], delay);
}

void Wifi::startSntp() {
    if (sntpStarted_) {
        return;
    }
    esp_sntp_config_t cfg = ESP_NETIF_SNTP_DEFAULT_CONFIG(kNtpServer);
    cfg.sync_cb = [](timeval* /*tv*/) {
        if (g_self != nullptr) {
            g_self->state_.set(StateKey::TimeValid, 1);
        }
        ESP_LOGI(kTag, "time synced");
    };
    if (esp_netif_sntp_init(&cfg) == ESP_OK) {
        sntpStarted_ = true;
    }
}

void Wifi::setSetup(WifiSetup s) {
    state_.set(StateKey::WifiSetup, static_cast<int32_t>(s));
}

void Wifi::extendSetup(int64_t atLeastUs) {
    const int64_t now = esp_timer_get_time();
    const int64_t deadline = std::max(setupDeadlineUs_.load(), now + atLeastUs);
    setupDeadlineUs_ = deadline;
    esp_timer_stop(timers_[kTimerSetup]);
    esp_timer_start_once(timers_[kTimerSetup], static_cast<uint64_t>(deadline - now));
}

// ---- Storage: NVS namespace "wifi" (encrypted in release builds)

bool Wifi::load() {
    nvs_handle_t nvs = 0;
    if (nvs_open(kNvsNamespace, NVS_READONLY, &nvs) != ESP_OK) {
        return false;
    }
    std::size_t len = saved_.ssid.size();
    bool ok = nvs_get_str(nvs, "ssid", saved_.ssid.data(), &len) == ESP_OK;
    len = saved_.pass.size();
    ok = ok && nvs_get_str(nvs, "pass", saved_.pass.data(), &len) == ESP_OK;
    len = saved_.tz.size();
    if (nvs_get_str(nvs, "tz", saved_.tz.data(), &len) != ESP_OK) {
        saved_.tz[0] = '\0';
    }
    nvs_close(nvs);
    return ok && validSsid(text(saved_.ssid)) && validPassphrase(text(saved_.pass));
}

void Wifi::save() const {
    nvs_handle_t nvs = 0;
    esp_err_t err = nvs_open(kNvsNamespace, NVS_READWRITE, &nvs);
    if (err == ESP_OK) {
        err = nvs_set_str(nvs, "ssid", saved_.ssid.data());
        if (err == ESP_OK) {
            err = nvs_set_str(nvs, "pass", saved_.pass.data());
        }
        if (err == ESP_OK) {
            err = nvs_set_str(nvs, "tz", saved_.tz.data());
        }
        if (err == ESP_OK) {
            err = nvs_commit(nvs);
        }
        nvs_close(nvs);
    }
    if (err != ESP_OK) {
        ESP_LOGE(kTag, "saving Wi-Fi failed: %s", esp_err_to_name(err));
    }
}

}  // namespace hamd::net
