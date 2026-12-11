#include "portal_server.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <string_view>

#include "esp_log.h"
#include "esp_wifi.h"
#include "hamd/net/dns_reply.hpp"
#include "hamd/net/portal_codec.hpp"
#include "hamd/net/wifi.hpp"
#include "lwip/sockets.h"
#include "unistd.h"

// web/portal.html, embedded by CMake (EMBED_TXTFILES adds a NUL).
extern const char kPortalHtmlStart[] asm("_binary_portal_html_start");
extern const char kPortalHtmlEnd[] asm("_binary_portal_html_end");

namespace hamd::net {

namespace {

constexpr const char* kTag = "portal";
constexpr uint16_t kDnsPort = 53;
constexpr int kDnsTimeoutMs = 300;
constexpr std::size_t kMaxBody = 512;
constexpr uint16_t kMaxNetworks = 20;

// The page is self-contained: no outside requests, inline script and style only.
constexpr const char* kCsp =
    "default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; connect-src 'self'; "
    "img-src data:; form-action 'none'; frame-ancestors 'none'";

Wifi& wifiOf(httpd_req_t* req) {
    return *static_cast<Wifi*>(req->user_ctx);
}

void commonHeaders(httpd_req_t* req) {
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    httpd_resp_set_hdr(req, "X-Content-Type-Options", "nosniff");
    httpd_resp_set_hdr(req, "Referrer-Policy", "no-referrer");
}

esp_err_t sendJson(httpd_req_t* req, std::string_view json, const char* status = "200 OK") {
    commonHeaders(req);
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_send(req, json.data(), static_cast<ssize_t>(json.size()));
}

esp_err_t getPage(httpd_req_t* req) {
    commonHeaders(req);
    httpd_resp_set_hdr(req, "Content-Security-Policy", kCsp);
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, kPortalHtmlStart, kPortalHtmlEnd - kPortalHtmlStart - 1);
}

// Any other URL (phones probe e.g. /generate_204 or /hotspot-detect.html):
// redirect to the page, which makes the phone show it as a captive portal.
esp_err_t redirect(httpd_req_t* req) {
    std::array<char, 32> location{};
    esp_netif_ip_info_t ip{};
    esp_netif_get_ip_info(wifiOf(req).hotspotNetif(), &ip);
    snprintf(location.data(), location.size(), "http://" IPSTR "/", IP2STR(&ip.ip));
    commonHeaders(req);
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", location.data());
    return httpd_resp_send(req, nullptr, 0);
}

esp_err_t getScan(httpd_req_t* req) {
    static std::array<wifi_ap_record_t, kMaxNetworks> records;
    static std::array<char, 2048> json;

    if (wifiOf(req).setupState() == WifiSetup::Joining) {
        return sendJson(req, R"({"error":"busy"})", "503 Service Unavailable");
    }
    const wifi_scan_config_t cfg{};
    if (esp_wifi_scan_start(&cfg, true) != ESP_OK) {
        return sendJson(req, R"({"error":"scan"})", "503 Service Unavailable");
    }
    auto count = static_cast<uint16_t>(records.size());
    if (esp_wifi_scan_get_ap_records(&count, records.data()) != ESP_OK) {
        count = 0;
    }
    std::sort(records.begin(), records.begin() + count,
              [](const wifi_ap_record_t& a, const wifi_ap_record_t& b) { return a.rssi > b.rssi; });

    TextBuffer out(json);
    out.raw(R"({"networks":[)");
    bool first = true;
    for (uint16_t i = 0; i < count; ++i) {
        const auto* ssid = reinterpret_cast<const char*>(records[i].ssid);
        const std::string_view name(ssid, strnlen(ssid, sizeof records[i].ssid));
        if (name.empty()) {
            continue;  // hidden network: use "Other network" on the page
        }
        const bool seen = std::any_of(records.begin(), records.begin() + i, [&](const wifi_ap_record_t& r) {
            return std::strncmp(reinterpret_cast<const char*>(r.ssid), ssid, sizeof r.ssid) == 0;
        });
        if (seen) {
            continue;  // same network, weaker access point
        }
        out.raw(first ? "{" : ",{").raw(R"("ssid":)").jsonString(name);
        out.raw(R"(,"rssi":)").number(records[i].rssi);
        out.raw(R"(,"secure":)").raw(records[i].authmode == WIFI_AUTH_OPEN ? "false}" : "true}");
        first = false;
    }
    out.raw("]}");
    if (!out.ok()) {
        return sendJson(req, R"({"networks":[]})");
    }
    return sendJson(req, out.view());
}

esp_err_t getStatus(httpd_req_t* req) {
    static constexpr std::array kStates{"off", "open", "joining", "joined", "failed"};
    static constexpr std::array kErrors{"", "password", "not_found", "timeout", "other"};
    const auto s = static_cast<std::size_t>(wifiOf(req).setupState());
    const auto e = static_cast<std::size_t>(wifiOf(req).joinError());
    std::array<char, 96> json{};
    TextBuffer out(json);
    out.raw(R"({"state":)").jsonString(s < kStates.size() ? kStates[s] : "off");
    out.raw(R"(,"error":)").jsonString(e < kErrors.size() ? kErrors[e] : "other").raw("}");
    return sendJson(req, out.view());
}

esp_err_t postConnect(httpd_req_t* req) {
    if (req->content_len == 0 || req->content_len > kMaxBody) {
        return sendJson(req, R"({"error":"size"})", "413 Content Too Large");
    }
    std::array<char, kMaxBody + 1> body{};
    std::size_t got = 0;
    while (got < req->content_len) {
        const int n = httpd_req_recv(req, body.data() + got, req->content_len - got);
        if (n == HTTPD_SOCK_ERR_TIMEOUT) {
            continue;
        }
        if (n <= 0) {
            return ESP_FAIL;
        }
        got += static_cast<std::size_t>(n);
    }
    const std::string_view form(body.data(), got);

    Credentials creds{};
    const int ssid = formValue(form, "ssid", creds.ssid);
    if (ssid < 0 || !validSsid({creds.ssid.data(), static_cast<std::size_t>(ssid)})) {
        return sendJson(req, R"({"error":"ssid"})", "400 Bad Request");
    }
    const int pass = formValue(form, "pass", creds.pass);
    if (pass < 0 || !validPassphrase({creds.pass.data(), static_cast<std::size_t>(pass)})) {
        return sendJson(req, R"({"error":"password"})", "400 Bad Request");
    }
    const int tz = formValue(form, "tz", creds.tz);
    if (tz >= 0 && !validTimeZone({creds.tz.data(), static_cast<std::size_t>(tz)})) {
        return sendJson(req, R"({"error":"tz"})", "400 Bad Request");
    }
    if (tz < 0) {
        creds.tz[0] = '\0';
    }

    wifiOf(req).requestJoin(creds);
    std::memset(body.data(), 0, body.size());  // do not leave the password on the stack
    return sendJson(req, R"({"ok":true})", "202 Accepted");
}

}  // namespace

bool PortalServer::start(Wifi& wifi) {
    if (http_ != nullptr) {
        return true;
    }
    wifi_ = &wifi;

    httpd_config_t cfg = HTTPD_DEFAULT_CONFIG();
    cfg.stack_size = 6144;
    cfg.max_uri_handlers = 6;
    cfg.max_open_sockets = 4;
    cfg.lru_purge_enable = true;
    cfg.uri_match_fn = httpd_uri_match_wildcard;
    if (httpd_start(&http_, &cfg) != ESP_OK) {
        http_ = nullptr;
        return false;
    }
    // Registration order matters: the catch-all redirect comes last.
    const std::array<httpd_uri_t, 5> routes{{
        {.uri = "/", .method = HTTP_GET, .handler = getPage, .user_ctx = &wifi},
        {.uri = "/scan", .method = HTTP_GET, .handler = getScan, .user_ctx = &wifi},
        {.uri = "/status", .method = HTTP_GET, .handler = getStatus, .user_ctx = &wifi},
        {.uri = "/connect", .method = HTTP_POST, .handler = postConnect, .user_ctx = &wifi},
        {.uri = "/*", .method = HTTP_GET, .handler = redirect, .user_ctx = &wifi},
    }};
    for (const auto& r : routes) {
        httpd_register_uri_handler(http_, &r);
    }

    if (dnsDone_ == nullptr) {
        dnsDone_ = xSemaphoreCreateBinary();
    }
    dnsRunning_ = true;
    if (xTaskCreate(dnsTask, "dns", 3072, this, 5, nullptr) != pdPASS) {
        dnsRunning_ = false;
        ESP_LOGE(kTag, "dns task");
    }
    return true;
}

void PortalServer::stop() {
    if (dnsRunning_.exchange(false)) {
        xSemaphoreTake(dnsDone_, portMAX_DELAY);
    }
    if (http_ != nullptr) {
        httpd_stop(http_);
        http_ = nullptr;
    }
}

void PortalServer::dnsTask(void* arg) {
    auto* self = static_cast<PortalServer*>(arg);
    const int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    if (sock >= 0) {
        sockaddr_in addr{};
        addr.sin_family = AF_INET;
        addr.sin_port = htons(kDnsPort);
        addr.sin_addr.s_addr = htonl(INADDR_ANY);
        timeval timeout{.tv_sec = 0, .tv_usec = kDnsTimeoutMs * 1000};
        setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof timeout);
        if (bind(sock, reinterpret_cast<sockaddr*>(&addr), sizeof addr) == 0) {
            esp_netif_ip_info_t info{};
            esp_netif_get_ip_info(self->wifi_->hotspotNetif(), &info);
            std::array<uint8_t, 4> ip{};
            std::memcpy(ip.data(), &info.ip.addr, ip.size());  // already network order

            std::array<uint8_t, 512> query{};
            std::array<uint8_t, 512> reply{};
            while (self->dnsRunning_) {
                sockaddr_in from{};
                socklen_t fromLen = sizeof from;
                const int n =
                    recvfrom(sock, query.data(), query.size(), 0, reinterpret_cast<sockaddr*>(&from), &fromLen);
                if (n <= 0) {
                    continue;
                }
                const std::size_t len = dnsReply({query.data(), static_cast<std::size_t>(n)}, reply, ip);
                if (len > 0) {
                    sendto(sock, reply.data(), len, 0, reinterpret_cast<sockaddr*>(&from), fromLen);
                }
            }
        } else {
            ESP_LOGE(kTag, "dns bind failed");
            while (self->dnsRunning_) {
                vTaskDelay(pdMS_TO_TICKS(kDnsTimeoutMs));
            }
        }
        close(sock);
    }
    xSemaphoreGive(self->dnsDone_);
    vTaskDelete(nullptr);
}

}  // namespace hamd::net
