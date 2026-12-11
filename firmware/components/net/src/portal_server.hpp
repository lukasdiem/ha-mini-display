#pragma once

#include <atomic>

#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace hamd::net {

class Wifi;

// The setup hotspot's servers: a DNS server that points every name at the
// display, and the setup page over HTTP. Only runs while the hotspot is open.
class PortalServer {
public:
    bool start(Wifi& wifi);
    void stop();

private:
    static void dnsTask(void* self);

    httpd_handle_t http_ = nullptr;
    Wifi* wifi_ = nullptr;
    std::atomic<bool> dnsRunning_{false};
    SemaphoreHandle_t dnsDone_ = nullptr;
};

}  // namespace hamd::net
