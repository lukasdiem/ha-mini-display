#include "hamd/zigbee/zigbee.hpp"

#include <sys/time.h>

#include <array>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <span>

#include "esp_check.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "esp_zigbee.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "hamd/zigbee/attributes.hpp"
#include "hamd/zigbee/zcl_time.hpp"

namespace hamd::zigbee {

namespace {

constexpr const char* kTag = "zigbee";

// Basic cluster strings are ZCL strings: length byte first.
constexpr char kManufacturer[] =
    "\x0F"
    "ha-mini-display";
constexpr char kModel[] =
    "\x0B"
    "HAMD-C6-147";
constexpr uint16_t kDeviceId = 0xFFF0;  // manufacturer range: "custom display"
constexpr uint8_t kMaxChildren = 10;
constexpr uint32_t kAllChannels = 0x07FFF800;  // 2.4 GHz channels 11 to 26

constexpr uint16_t kCoordinator = 0x0000;
constexpr uint8_t kCoordinatorEndpoint = 1;

constexpr uint64_t kSecondUs = 1000ULL * 1000ULL;
constexpr uint64_t kSteerRetryUs = 30 * kSecondUs;
constexpr uint64_t kTimeRetryUs = 30 * kSecondUs;
constexpr uint64_t kTimeSyncUs = 60 * 60 * kSecondUs;  // hourly; also picks up DST changes
constexpr int64_t kStaleAfterUs = 6LL * 60 * 60 * static_cast<int64_t>(kSecondUs);
constexpr uint32_t kTaskStack = 6144;

}  // namespace

// Everything that talks to the stack. Callbacks from the stack have no context
// pointer, so the one instance lives here.
struct Stack {
    static inline Zigbee* self = nullptr;
    static inline esp_timer_handle_t steerTimer = nullptr;
    static inline esp_timer_handle_t timeTimer = nullptr;
    static inline std::array<char, 24> ourTimeZone{};
    static inline int64_t lastSyncUs = 0;
    static inline bool staleReported = false;

    static void task(void* /*arg*/);
    static void createDevice();
    static void restoreSettings();
    static bool onSignal(const ezb_app_signal_t* signal);
    static void onAction(ezb_zcl_core_action_callback_id_t id, void* message);
    static void onAttributeSet(ezb_zcl_set_attr_value_message_t& msg);
    static void onReadResponse(const ezb_zcl_cmd_read_attr_rsp_message_t& msg);
    static void requestTime();
    static void applyTime(uint32_t utc, uint32_t local);
    static void joined();
    static void setStatus(ZigbeeStatus s) { self->state_.set(StateKey::ZigbeeStatus, static_cast<int32_t>(s)); }

    // Timers fire on the esp_timer task: take the stack lock first.
    static void steerLater() {
        esp_timer_stop(steerTimer);
        esp_timer_start_once(steerTimer, kSteerRetryUs);
    }
    static void timeLater(uint64_t us) {
        esp_timer_stop(timeTimer);
        esp_timer_start_once(timeTimer, us);
    }
    static void onSteerTimer(void* /*arg*/) {
        esp_zigbee_lock_acquire(portMAX_DELAY);
        ezb_bdb_start_top_level_commissioning(EZB_BDB_MODE_NETWORK_STEERING);
        esp_zigbee_lock_release();
    }
    static void onTimeTimer(void* /*arg*/) {
        if (!staleReported && esp_timer_get_time() - lastSyncUs > kStaleAfterUs) {
            staleReported = true;
            if (self->onTimeStale_ != nullptr) {
                self->onTimeStale_(self->timeCtx_);
            }
        }
        esp_zigbee_lock_acquire(portMAX_DELAY);
        requestTime();
        esp_zigbee_lock_release();
        timeLater(kTimeRetryUs);  // replaced by the hourly sync once an answer arrives
    }
};

esp_err_t Zigbee::start() {
    Stack::self = this;
    const esp_timer_create_args_t steer{.callback = Stack::onSteerTimer,
                                        .arg = nullptr,
                                        .dispatch_method = ESP_TIMER_TASK,
                                        .name = "zb_steer",
                                        .skip_unhandled_events = true};
    ESP_RETURN_ON_ERROR(esp_timer_create(&steer, &Stack::steerTimer), kTag, "timer");
    const esp_timer_create_args_t time{.callback = Stack::onTimeTimer,
                                       .arg = nullptr,
                                       .dispatch_method = ESP_TIMER_TASK,
                                       .name = "zb_time",
                                       .skip_unhandled_events = true};
    ESP_RETURN_ON_ERROR(esp_timer_create(&time, &Stack::timeTimer), kTag, "timer");

    state_.set(StateKey::ZigbeeStatus, static_cast<int32_t>(ZigbeeStatus::Starting));
    return xTaskCreate(Stack::task, "zigbee", kTaskStack, nullptr, 5, nullptr) == pdPASS ? ESP_OK : ESP_ERR_NO_MEM;
}

void Stack::task(void* /*arg*/) {
    esp_zigbee_config_t config{};
    config.device_config.device_type = EZB_NWK_DEVICE_TYPE_ROUTER;
    config.device_config.install_code_policy = false;
    config.device_config.zczr_config.max_children = kMaxChildren;
    config.platform_config.storage_partition_name = "nvs";  // encrypted in release builds
    config.platform_config.radio_config.radio_mode = ESP_ZIGBEE_RADIO_MODE_NATIVE;

    ESP_ERROR_CHECK(esp_zigbee_init(&config));
    ESP_ERROR_CHECK(ezb_bdb_set_primary_channel_set(kAllChannels));
    ESP_ERROR_CHECK(ezb_app_signal_add_handler(onSignal));
    createDevice();
    ezb_zcl_core_action_handler_register(onAction);
    ESP_ERROR_CHECK(esp_zigbee_start(false));
    esp_zigbee_launch_mainloop();  // runs until the stack stops

    esp_zigbee_deinit();
    vTaskDelete(nullptr);
}

void Stack::createDevice() {
    ezb_af_device_desc_t device = ezb_af_create_device_desc();

    ezb_zcl_basic_cluster_server_config_t basicCfg{};
    basicCfg.zcl_version = EZB_ZCL_BASIC_ZCL_VERSION_DEFAULT_VALUE;
    basicCfg.power_source = EZB_ZCL_BASIC_POWER_SOURCE_DC_SOURCE;  // USB
    ezb_zcl_cluster_desc_t basic = ezb_zcl_basic_create_cluster_desc(&basicCfg, EZB_ZCL_CLUSTER_SERVER);
    ezb_zcl_basic_cluster_desc_add_attr(basic, EZB_ZCL_ATTR_BASIC_MANUFACTURER_NAME_ID, kManufacturer);
    ezb_zcl_basic_cluster_desc_add_attr(basic, EZB_ZCL_ATTR_BASIC_MODEL_IDENTIFIER_ID, kModel);

    ezb_zcl_identify_cluster_server_config_t identifyCfg{};
    identifyCfg.identify_time = EZB_ZCL_IDENTIFY_IDENTIFY_TIME_DEFAULT_VALUE;
    ezb_zcl_cluster_desc_t identify = ezb_zcl_identify_create_cluster_desc(&identifyCfg, EZB_ZCL_CLUSTER_SERVER);

    // Client: we read the coordinator's time.
    ezb_zcl_cluster_desc_t time = ezb_zcl_time_create_cluster_desc(nullptr, EZB_ZCL_CLUSTER_CLIENT);

    ezb_zcl_custom_cluster_config_t customCfg{};
    customCfg.cluster_id = kClusterId;
    customCfg.init_func = [](uint8_t /*ep*/) {};
    customCfg.deinit_func = [](uint8_t /*ep*/) {};
    ezb_zcl_cluster_desc_t custom = ezb_zcl_custom_create_cluster_desc(&customCfg, EZB_ZCL_CLUSTER_SERVER);
    for (const Attribute& a : kAttributes) {
        uint8_t access = EZB_ZCL_ATTR_ACCESS_READ_WRITE;
        if (a.persistent) {
            access |= EZB_ZCL_ATTR_ACCESS_PERSISTENT;
        }
        const auto v8 = static_cast<uint8_t>(a.initial);
        const auto v16 = static_cast<uint16_t>(a.initial);
        const void* initial = a.type == ZclType::Uint16 ? static_cast<const void*>(&v16) : &v8;
        ESP_ERROR_CHECK(
            ezb_zcl_custom_cluster_desc_add_attr(custom, a.id, static_cast<uint8_t>(a.type), access, initial));
    }

    ezb_af_ep_config_t epCfg{};
    epCfg.ep_id = kEndpoint;
    epCfg.app_profile_id = EZB_AF_HA_PROFILE_ID;
    epCfg.app_device_id = kDeviceId;
    ezb_af_ep_desc_t ep = ezb_af_create_endpoint_desc(&epCfg);
    ESP_ERROR_CHECK(ezb_af_endpoint_add_cluster_desc(ep, basic));
    ESP_ERROR_CHECK(ezb_af_endpoint_add_cluster_desc(ep, identify));
    ESP_ERROR_CHECK(ezb_af_endpoint_add_cluster_desc(ep, time));
    ESP_ERROR_CHECK(ezb_af_endpoint_add_cluster_desc(ep, custom));
    ESP_ERROR_CHECK(ezb_af_device_add_endpoint_desc(device, ep));
    ESP_ERROR_CHECK(ezb_af_device_desc_register(device));
}

// Settings are persistent attributes: after a restart the stack has their last
// values, which go back into StateStore.
void Stack::restoreSettings() {
    for (const Attribute& a : kAttributes) {
        if (!a.persistent) {
            continue;
        }
        ezb_zcl_attr_desc_t desc =
            ezb_zcl_get_attr_desc(kEndpoint, kClusterId, EZB_ZCL_CLUSTER_SERVER, a.id, EZB_ZCL_STD_MANUF_CODE);
        std::array<uint8_t, 2> raw{};
        if (desc == nullptr || ezb_zcl_attr_desc_get_value(desc, raw.data()) != EZB_ERR_NONE) {
            continue;
        }
        if (const auto v = decode(a, static_cast<uint8_t>(a.type), raw)) {
            self->state_.set(a.key, *v);
        }
    }
}

bool Stack::onSignal(const ezb_app_signal_t* signal) {
    const ezb_app_signal_type_t type = ezb_app_signal_get_type(signal);
    switch (type) {
        case EZB_ZDO_SIGNAL_SKIP_STARTUP:
            ezb_bdb_start_top_level_commissioning(EZB_BDB_MODE_INITIALIZATION);
            break;
        case EZB_BDB_SIGNAL_DEVICE_FIRST_START:
        case EZB_BDB_SIGNAL_DEVICE_REBOOT: {
            const auto status = *static_cast<const ezb_bdb_comm_status_t*>(ezb_app_signal_get_params(signal));
            if (status != EZB_BDB_STATUS_SUCCESS) {
                ESP_LOGW(kTag, "start failed (0x%02x), retrying", status);
                setStatus(ZigbeeStatus::Pairing);
                steerLater();
                break;
            }
            restoreSettings();
            if (ezb_bdb_is_factory_new()) {
                ESP_LOGI(kTag, "not paired: searching for a network (put ZHA in pairing mode)");
                setStatus(ZigbeeStatus::Pairing);
                ezb_bdb_start_top_level_commissioning(EZB_BDB_MODE_NETWORK_STEERING);
            } else {
                joined();
            }
            break;
        }
        case EZB_BDB_SIGNAL_STEERING: {
            const auto status = *static_cast<const ezb_bdb_comm_status_t*>(ezb_app_signal_get_params(signal));
            if (status == EZB_BDB_STATUS_SUCCESS) {
                ESP_LOGI(kTag, "joined PAN 0x%04hx on channel %d", ezb_nwk_get_panid(), ezb_nwk_get_current_channel());
                joined();
            } else {
                steerLater();
            }
            break;
        }
        case EZB_ZDO_SIGNAL_LEAVE:
            ESP_LOGI(kTag, "left the network; searching again");
            setStatus(ZigbeeStatus::Pairing);
            esp_timer_stop(timeTimer);
            ezb_bdb_start_top_level_commissioning(EZB_BDB_MODE_NETWORK_STEERING);
            break;
        default:
            ESP_LOGD(kTag, "signal %s", ezb_app_signal_to_string(type));
            break;
    }
    return true;
}

void Stack::joined() {
    setStatus(ZigbeeStatus::Joined);
    requestTime();
    timeLater(kTimeRetryUs);
}

void Stack::onAction(ezb_zcl_core_action_callback_id_t id, void* message) {
    switch (id) {
        case EZB_ZCL_CORE_SET_ATTR_VALUE_CB_ID:
            onAttributeSet(*static_cast<ezb_zcl_set_attr_value_message_t*>(message));
            break;
        case EZB_ZCL_CORE_READ_ATTR_RSP_CB_ID:
            onReadResponse(*static_cast<const ezb_zcl_cmd_read_attr_rsp_message_t*>(message));
            break;
        default:
            break;
    }
}

void Stack::onAttributeSet(ezb_zcl_set_attr_value_message_t& msg) {
    if (msg.info.cluster_id != kClusterId || msg.info.dst_ep != kEndpoint) {
        return;
    }
    const auto& attr = msg.in.attribute;
    const Attribute* a = find(attr.id);
    if (a == nullptr || attr.data.value == nullptr) {
        msg.out.result = EZB_ZCL_STATUS_UNSUP_ATTRIB;
        return;
    }
    const std::span<const uint8_t> bytes(static_cast<const uint8_t*>(attr.data.value), attr.data.size);
    const auto value = decode(*a, attr.data.type, bytes);
    if (!value) {
        msg.out.result = EZB_ZCL_STATUS_INVALID_VALUE;
        return;
    }
    self->state_.set(a->key, *value);
    msg.out.result = EZB_ZCL_STATUS_SUCCESS;
}

void Stack::requestTime() {
    static std::array<uint16_t, 2> attrs{EZB_ZCL_ATTR_TIME_TIME_ID, EZB_ZCL_ATTR_TIME_LOCAL_TIME_ID};
    ezb_zcl_read_attr_cmd_t cmd{};
    cmd.cmd_ctrl.dst_addr.addr_mode = EZB_ADDR_MODE_SHORT;
    cmd.cmd_ctrl.dst_addr.u.short_addr = kCoordinator;
    cmd.cmd_ctrl.dst_ep = kCoordinatorEndpoint;
    cmd.cmd_ctrl.src_ep = kEndpoint;
    cmd.cmd_ctrl.cluster_id = EZB_ZCL_CLUSTER_ID_TIME;
    cmd.cmd_ctrl.fc.direction = EZB_ZCL_CMD_DIRECTION_TO_SRV;
    cmd.payload.attr_number = attrs.size();
    cmd.payload.attr_field = attrs.data();
    if (ezb_zcl_read_attr_cmd_req(&cmd) != EZB_ERR_NONE) {
        ESP_LOGW(kTag, "time request not sent");
    }
}

void Stack::onReadResponse(const ezb_zcl_cmd_read_attr_rsp_message_t& msg) {
    if (msg.info.cluster_id != EZB_ZCL_CLUSTER_ID_TIME) {
        return;
    }
    uint32_t utc = kZclTimeInvalid;
    uint32_t local = kZclTimeInvalid;
    for (const ezb_zcl_read_attr_rsp_variable_t* v = msg.in.variables; v != nullptr; v = v->next) {
        if (v->status != EZB_ZCL_STATUS_SUCCESS || v->attr_value == nullptr) {
            continue;
        }
        if (v->attr_id == EZB_ZCL_ATTR_TIME_TIME_ID) {
            std::memcpy(&utc, v->attr_value, sizeof utc);
        } else if (v->attr_id == EZB_ZCL_ATTR_TIME_LOCAL_TIME_ID) {
            std::memcpy(&local, v->attr_value, sizeof local);
        }
    }
    if (utc == kZclTimeInvalid || utc == 0) {
        return;  // coordinator has no time yet; the retry timer asks again
    }
    applyTime(utc, local);
    timeLater(kTimeSyncUs);
}

void Stack::applyTime(uint32_t utc, uint32_t local) {
    const timeval tv{.tv_sec = static_cast<time_t>(toUnix(utc)), .tv_usec = 0};
    settimeofday(&tv, nullptr);

    // Keep a time zone picked during Wi-Fi setup (it knows the DST rules);
    // otherwise use the coordinator's current offset.
    const char* current = std::getenv("TZ");
    const bool ours = current == nullptr || std::strcmp(current, ourTimeZone.data()) == 0;
    if (ours && local != kZclTimeInvalid) {
        ourTimeZone = posixTimeZone(utcOffsetSeconds(utc, local));
        setenv("TZ", ourTimeZone.data(), 1);
        tzset();
    }
    self->state_.set(StateKey::TimeValid, 1);
    ESP_LOGI(kTag, "time set from the coordinator");
    lastSyncUs = esp_timer_get_time();
    staleReported = false;
    if (self->onTimeSynced_ != nullptr) {
        self->onTimeSynced_(self->timeCtx_);
    }
}

}  // namespace hamd::zigbee
