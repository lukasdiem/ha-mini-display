# Development

## Toolchain

The ESP-IDF version is pinned once, by tag and digest, in `.devcontainer/Dockerfile`.
`make build`, CI and the VS Code devcontainer all use that image, so builds match
everywhere. A native ESP-IDF 5.5 install also works (`cd firmware && idf.py build`).

Component versions are declared in each component's `idf_component.yml` and locked in
`firmware/dependencies.lock`, which is committed. CI fails if a build changes it.
To upgrade: `idf.py update-dependencies` in a PR. Dependabot opens PRs for the IDF image
and GitHub Actions.

## Make targets

| Target | What it does |
|---|---|
| `make build` | Firmware, development config |
| `make build-release` | Firmware with Secure Boot v2, flash encryption and anti-rollback (unsigned) |
| `make flash PORT=/dev/ttyACM0` | Flash and monitor from Docker (Linux only) |
| `make flash-host PORT=…` | Flash the last build with esptool on the host (macOS, Windows) |
| `make sim` | Renders every scenario in every language to `build/screens/`, fails on text that does not fit |
| `make test` | Host unit tests with ASan and UBSan |
| `make format` / `format-check` | clang-format |
| `make tidy` / `cppcheck` | Static analysis |
| `make i18n-check` | Translation coverage; fails for languages marked `complete: true` |
| `make fonts` / `fonts-check` | Regenerate fonts (needs Node.js) / check they cover every translated character |

## Code layout and rules

`core`, `ui` and `apps` never include ESP-IDF headers, so they build for the host
simulator and tests too. Each component's `CMakeLists.txt` has an ESP-IDF branch and a
plain CMake branch. Board specifics live only in `components/board`.

`net` holds Wi-Fi. Its text and DNS handling (`portal_codec`, `dns_reply`) is pure C++ and
unit tested on the host, including a random-input test under AddressSanitizer. `wifi.cpp`
and `portal_server.cpp` use ESP-IDF and only compile in the firmware build. The UI reaches
Wi-Fi only through the `hamd::WifiControl` interface in `core`, and the simulator uses a
stand-in for it. The setup page is one self-contained file, `net/web/portal.html`, embedded
into the firmware. Its English and German texts live in that file.

C++20, no exceptions, no RTTI, no heap after startup where avoidable. Apps get data only
from `StateStore`; they never see Zigbee. LVGL is used through its C API, with small
helpers in `ui/` (`ui::label`, `theme::`).

## Adding an app

1. `firmware/components/apps/src/<name>/<name>_app.{hpp,cpp}`, a class derived from `hamd::App`.
2. Add it at the end of `registerAll()` in `apps/src/registry.cpp` and of `AppIndex`.
3. Add its sources to `apps/CMakeLists.txt`.
4. Add scenarios in `host/sim/scenarios.cpp` so CI renders and fit-checks it.

Take every colour, font and size from `ui/include/hamd/theme.hpp`, and create labels with
`ui::label()` so each has a width and a line limit the text-fit check can verify.

## Gestures

Handled once, in the app manager: tap wakes, swipe left/right moves between apps that
have something to show, long press opens settings. An alert cannot be swiped away.

## Simulator

`build/host/sim/hamd-sim [--lang de] [--check]`, run from the repository root, renders to `build/screens/` headlessly with a fixed
time (Wed 9 Dec 2026, 21:14, as in the UI spec). For an interactive window install SDL2
and configure with `cmake -S host -B build/host-sdl -DHAMD_SIM_SDL=ON`, then run
`build/host-sdl/sim/hamd-sim --sdl`.
