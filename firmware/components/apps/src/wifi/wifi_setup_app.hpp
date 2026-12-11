#pragma once

#include <array>

#include "hamd/app.hpp"
#include "hamd/state_store.hpp"
#include "hamd/wifi_control.hpp"

namespace hamd::apps {

// Wi-Fi setup by phone: shows a QR code for the setup hotspot and follows the
// progress made on the phone's setup page. Takes over the screen while the
// hotspot is open (long-press anywhere opens it) and steps aside when it closes.
class WifiSetupApp final : public App {
public:
    WifiSetupApp(StateStore& state, WifiControl& wifi) : state_(state), wifi_(wifi) {}

    [[nodiscard]] std::string_view id() const override { return "wifi"; }
    void build(lv_obj_t* screen) override;
    void onShow() override;
    void onHide() override;
    void onState(StateKey key) override;
    void onLanguageChanged() override { refresh(); }
    [[nodiscard]] Priority wantsFocus() const override;
    [[nodiscard]] bool isPage() const override { return false; }

private:
    static void onTick(lv_timer_t* timer);
    static void onBack(lv_event_t* e);
    void buildBackButton(lv_obj_t* screen);
    void refresh();
    void updateCountdown();

    StateStore& state_;
    WifiControl& wifi_;
    SetupInfo info_{};
    lv_timer_t* timer_ = nullptr;

    lv_obj_t* title_ = nullptr;
    // Hotspot open: QR code and how to use it
    lv_obj_t* portal_ = nullptr;
    lv_obj_t* qr_ = nullptr;
    lv_obj_t* scan_ = nullptr;
    lv_obj_t* hotspot_ = nullptr;
    lv_obj_t* password_ = nullptr;
    lv_obj_t* then_ = nullptr;
    lv_obj_t* footer_ = nullptr;
    // Testing or saved
    lv_obj_t* progress_ = nullptr;
    lv_obj_t* headline_ = nullptr;
    lv_obj_t* network_ = nullptr;
    lv_obj_t* detail_ = nullptr;

    std::array<char, 96> qrShown_{};  // regenerate the code only when it changes
    std::array<char, 48> passwordText_{};
    std::array<char, 48> footerText_{};
};

}  // namespace hamd::apps
