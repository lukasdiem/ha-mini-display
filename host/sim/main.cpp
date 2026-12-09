// Host simulator for the display UI.
//
//   hamd-sim --out DIR [--lang CODE|all] [--check]
//       Renders every scenario in every language to DIR/<lang>/<scenario>.png,
//       writes DIR/index.html, and with --check exits 1 if any text does not fit.
//   hamd-sim --sdl
//       Interactive window (build with -DHAMD_SIM_SDL=ON).

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <sstream>
#include <string>
#include <vector>

#include "fit_check.hpp"
#include "hamd/app_manager.hpp"
#include "hamd/apps/registry.hpp"
#include "hamd/i18n.hpp"
#include "hamd/state_store.hpp"
#include "hamd/theme.hpp"
#include "hamd/time_source.hpp"
#include "lvgl.h"
#include "png.hpp"
#include "scenarios.hpp"

namespace {

using namespace hamd;  // NOLINT(google-build-using-namespace)

constexpr uint32_t kW = theme::kScreenWidth;
constexpr uint32_t kH = theme::kScreenHeight;

std::array<uint16_t, static_cast<std::size_t>(kW) * kH> g_frame{};
uint32_t g_ticks = 0;

uint32_t tick() {
    return g_ticks;
}

void flush(lv_display_t* disp, const lv_area_t* /*area*/, uint8_t* /*px*/) {
    lv_display_flush_ready(disp);
}

LocalTime simNow() {
    return sim::g_time;
}

struct Options {
    std::string out = "screenshots";
    std::string lang = "all";
    bool check = false;
    bool sdl = false;
};

int usage() {
    static_cast<void>(std::fprintf(stderr, "usage: hamd-sim [--out DIR] [--lang CODE|all] [--check] [--sdl]\n"));
    return 2;
}

void writeIndex(const Options& opt, const std::vector<const i18n::LangInfo*>& langs) {
    std::ostringstream f;
    f << "<!doctype html><meta charset=utf-8><title>ha-mini-display screens</title>"
         "<style>body{background:#222;color:#ddd;font:14px system-ui;margin:24px}"
         "table{border-spacing:16px}img{width:172px;height:320px;border-radius:22px;image-rendering:pixelated}"
         "td{vertical-align:top;text-align:center}</style><table><tr><th></th>";
    for (const auto* l : langs) {
        f << "<th>" << l->name << "</th>";
    }
    f << "</tr>";
    for (const auto& s : sim::scenarios()) {
        f << "<tr><td>" << s.name << "</td>";
        for (const auto* l : langs) {
            f << "<td><img src=\"" << l->code << "/" << s.name << ".png\" alt=\"" << s.name << " " << l->code
              << "\"></td>";
        }
        f << "</tr>";
    }
    f << "</table>\n";
    const std::string html = f.str();
    const std::string path = opt.out + "/index.html";
    if (!sim::writeFile(path, {reinterpret_cast<const uint8_t*>(html.data()), html.size()})) {
        static_cast<void>(std::fprintf(stderr, "cannot write %s\n", path.c_str()));
    }
}

// Screenshots go only below the current directory, as a plain relative path.
bool safeOutDir(const std::string& out) {
    const std::filesystem::path p(out);
    if (out.empty() || p.is_absolute()) {
        return false;
    }
    const std::filesystem::path normal = p.lexically_normal();
    return std::ranges::none_of(normal, [](const std::filesystem::path& part) { return part == ".."; });
}

int renderAll(const Options& opt) {
    lv_display_t* disp = lv_display_create(static_cast<int32_t>(kW), static_cast<int32_t>(kH));
    lv_display_set_color_format(disp, LV_COLOR_FORMAT_RGB565);
    lv_display_set_buffers(disp, g_frame.data(), nullptr, sizeof g_frame, LV_DISPLAY_RENDER_MODE_DIRECT);
    lv_display_set_flush_cb(disp, flush);

    static StateStore state;
    static AppManager manager(state);
    apps::registerAll(manager, state);
    manager.start();

    std::vector<const i18n::LangInfo*> langs;
    for (const auto& info : i18n::kLanguages) {
        if (opt.lang == "all" || opt.lang == info.code) {
            langs.push_back(&info);
        }
    }
    if (langs.empty()) {
        static_cast<void>(std::fprintf(stderr, "unknown language '%s'\n", opt.lang.c_str()));
        return 2;
    }

    int problems = 0;
    int renders = 0;
    for (const auto* lang : langs) {
        std::filesystem::create_directories(opt.out + "/" + lang->code);
        state.set(StateKey::Language, static_cast<int32_t>(lang->lang));
        for (const auto& sc : sim::scenarios()) {
            for (int v = 0; v < sc.variants; ++v) {
                sc.setup(state, v);
                state.dispatch();
                manager.show(sc.app);
                // Faces refresh from the clock on show; force it for each variant.
                if (App* app = manager.current()) {
                    app->onShow();
                    app->onLanguageChanged();
                }
                lv_obj_invalidate(lv_screen_active());
                lv_refr_now(disp);
                ++renders;

                for (const auto& p : sim::checkTextFit(lv_screen_active())) {
                    std::printf("FIT %s/%s#%d: %s\n", lang->code, std::string(sc.name).c_str(), v, p.c_str());
                    ++problems;
                }
                if (v == 0) {
                    const std::string path = opt.out + "/" + lang->code + "/" + std::string(sc.name) + ".png";
                    if (!sim::writePng(path, g_frame, kW, kH)) {
                        static_cast<void>(std::fprintf(stderr, "cannot write %s\n", path.c_str()));
                        return 1;
                    }
                }
            }
        }
    }
    writeIndex(opt, langs);
    std::printf("%d renders in %zu language(s), %d text-fit problem(s). Screenshots: %s/index.html\n", renders,
                langs.size(), problems, opt.out.c_str());
    return opt.check && problems > 0 ? 1 : 0;
}

#ifdef HAMD_SIM_SDL
int runWindow() {
    lv_display_t* disp = lv_sdl_window_create(static_cast<int32_t>(kW), static_cast<int32_t>(kH));
    lv_sdl_mouse_create();
    (void)disp;
    time_source::setNowFn(nullptr);  // real clock
    static StateStore state;
    static AppManager manager(state);
    apps::registerAll(manager, state);
    state.set(StateKey::TimeValid, 1);
    manager.start();
    for (;;) {
        state.dispatch();
        const uint32_t wait = lv_timer_handler();
        SDL_Delay(wait < 5 ? 5 : (wait > 33 ? 33 : wait));
    }
}
#endif

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--out" && i + 1 < argc) {
            opt.out = argv[++i];
        } else if (a == "--lang" && i + 1 < argc) {
            opt.lang = argv[++i];
        } else if (a == "--check") {
            opt.check = true;
        } else if (a == "--sdl") {
            opt.sdl = true;
        } else {
            return usage();
        }
    }

    if (!safeOutDir(opt.out)) {
        static_cast<void>(std::fprintf(stderr, "--out must be a relative path below the current directory\n"));
        return 2;
    }

    lv_init();
    time_source::setNowFn(simNow);

    if (opt.sdl) {
#ifdef HAMD_SIM_SDL
        lv_tick_set_cb(SDL_GetTicks);
        return runWindow();
#else
        static_cast<void>(std::fprintf(stderr, "built without SDL; configure with -DHAMD_SIM_SDL=ON\n"));
        return 2;
#endif
    }
    lv_tick_set_cb(tick);
    return renderAll(opt);
}
