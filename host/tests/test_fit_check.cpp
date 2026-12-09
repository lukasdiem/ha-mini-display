#include <doctest/doctest.h>

#include <array>

#include "fit_check.hpp"
#include "hamd/theme.hpp"
#include "hamd/widgets.hpp"

using namespace hamd;  // NOLINT(google-build-using-namespace)

namespace {

struct Screen {
    Screen() : disp(lv_display_create(theme::kScreenWidth, theme::kScreenHeight)), scr(lv_obj_create(nullptr)) {
        lv_display_set_buffers(disp, buf.data(), nullptr, sizeof buf, LV_DISPLAY_RENDER_MODE_PARTIAL);
        lv_display_set_flush_cb(disp, [](lv_display_t* d, const lv_area_t*, uint8_t*) { lv_display_flush_ready(d); });
        theme::styleScreen(scr);
    }
    ~Screen() {
        lv_obj_delete(scr);
        lv_display_delete(disp);
    }
    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;
    Screen(Screen&&) = delete;
    Screen& operator=(Screen&&) = delete;

    lv_display_t* disp;
    lv_obj_t* scr;
    std::array<uint8_t, std::size_t{172} * 20 * 2> buf{};
};

lv_obj_t* place(lv_obj_t* scr, const char* text, int32_t width, uint8_t lines, int32_t x, int32_t y) {
    lv_obj_t* l = ui::label(scr, {.font = theme::fonts().body, .width = width, .maxLines = lines});
    lv_label_set_text(l, text);
    lv_obj_set_pos(l, x, y);
    return l;
}

}  // namespace

TEST_CASE("text that fits passes") {
    Screen s;
    place(s.scr, "Wed, 9 Dec", 136, 1, 18, 100);
    CHECK(sim::checkTextFit(s.scr).empty());
}

TEST_CASE("text that wraps past its line limit is reported") {
    Screen s;
    place(s.scr, "Nach dem Ausräumen OK tippen", 80, 1, 18, 100);
    const auto problems = sim::checkTextFit(s.scr);
    REQUIRE(problems.size() == 1);
    CHECK(problems[0].find("wraps to") != std::string::npos);
}

TEST_CASE("a word wider than its label is reported") {
    Screen s;
    place(s.scr, "Waschmaschinenprogramm", 60, 3, 18, 100);
    const auto problems = sim::checkTextFit(s.scr);
    CHECK_FALSE(problems.empty());
    CHECK(problems.back().find("is wider than") != std::string::npos);
}

TEST_CASE("text in a rounded corner or off screen is reported") {
    Screen s;
    place(s.scr, "Corner", LV_SIZE_CONTENT, 1, 2, 2);
    place(s.scr, "Off", LV_SIZE_CONTENT, 1, 160, 150);
    const auto problems = sim::checkTextFit(s.scr);
    REQUIRE(problems.size() == 2);
    CHECK(problems[0].find("rounded corner") != std::string::npos);
    CHECK(problems[1].find("off screen") != std::string::npos);
}

TEST_CASE("hidden labels are ignored") {
    Screen s;
    lv_obj_t* l = place(s.scr, "Nach dem Ausräumen OK tippen", 40, 1, 18, 100);
    lv_obj_add_flag(l, LV_OBJ_FLAG_HIDDEN);
    CHECK(sim::checkTextFit(s.scr).empty());
}
