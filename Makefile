# One-command entry points. Firmware builds run in the pinned ESP-IDF Docker
# image, so the only requirement is Docker. Host targets (sim, tests) need
# cmake, ninja, a C++20 compiler and python3 with PyYAML.
#
#   make build        firmware (dev config)            -> firmware/build/
#   make build-release firmware with secure boot config, unsigned (CI signs it)
#   make sbom         SPDX SBOM of the release build; make sbom-check looks up known CVEs
#   make flash PORT=/dev/ttyACM0   flash + monitor from Docker (Linux only)
#   make flash-host PORT=...       flash the last build with esptool on the host (macOS, Windows, Linux)
#   make size         firmware size report
#   make sim          render all screens in all languages -> build/screens/index.html
#   make test         host unit tests (ASan + UBSan)
#   make check        everything CI checks except the firmware build
#   make format       apply clang-format
#   make fonts        regenerate fonts after adding characters (needs node)

IDF_IMAGE := $(shell tools/idf-image.sh)
# The container runs as root (the image keeps ESP-IDF state under /opt/esp) and
# hands the build output back to the calling user afterwards.
DOCKER_RUN := docker run --rm -v "$(CURDIR)":/project -w /project/firmware -e HOME=/tmp
HOST_IDS := $(shell id -u):$(shell id -g)
# $(call idf,<command>): run a shell command in the pinned image.
idf = $(DOCKER_RUN) $(IDF_IMAGE) sh -c 'git config --global --add safe.directory "*"; $(1); rc=$$?; \
	chown -R $(HOST_IDS) /project/firmware; exit $$rc'
HOST_BUILD := build/host
ESP_IDF_SBOM_VERSION := 1.5.0
CXX_SOURCES = $(shell git ls-files --cached --others --exclude-standard 'firmware/components/core/*.[ch]pp' 'firmware/components/ui/*.[ch]pp' \
	'firmware/components/apps/*.[ch]pp' 'firmware/components/net/*.[ch]pp' 'firmware/components/zigbee/*.[ch]pp' 'firmware/components/board/*.[ch]pp' 'firmware/main/*.cpp' \
	'host/*.[ch]pp')
# Device-only sources (board, main, net/src/wifi*, portal_server, zigbee/src/zigbee.cpp) are compiled by CI's firmware build instead.
TIDY_SOURCES = $(filter %.cpp,$(filter-out firmware/components/board/% firmware/main/% firmware/components/net/src/wifi.cpp firmware/components/net/src/portal_server.cpp firmware/components/zigbee/src/zigbee.cpp,$(CXX_SOURCES)))

.PHONY: build size build-release sbom sbom-check flash flash-host idf-shell host sim test check format format-check tidy cppcheck i18n-check fonts fonts-check quirk-check clean

build:
	$(call idf,idf.py build && idf.py merge-bin)

size:
	$(call idf,idf.py size)

build-release:
	echo "CONFIG_BOOTLOADER_APP_SECURE_VERSION=$$(cat firmware/secure_version)" > firmware/sdkconfig.secure_version
	$(call idf,idf.py -B build-release -D SDKCONFIG=build-release/sdkconfig \
		-D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.release;sdkconfig.secure_version" build)

# SPDX SBOM of the release build (all ESP-IDF and managed components), via Espressif's esp-idf-sbom.
sbom:
	$(call idf,python -m venv /tmp/sbom && /tmp/sbom/bin/pip install --quiet esp-idf-sbom==$(ESP_IDF_SBOM_VERSION) && \
		/tmp/sbom/bin/esp-idf-sbom create build-release/project_description.json --output-file build-release/sbom.spdx)

# Known-vulnerability check of the SBOM against the NVD (needs network access).
sbom-check:
	$(call idf,python -m venv /tmp/sbom && /tmp/sbom/bin/pip install --quiet esp-idf-sbom==$(ESP_IDF_SBOM_VERSION) && \
		/tmp/sbom/bin/esp-idf-sbom check build-release/sbom.spdx)

flash:
	$(DOCKER_RUN) -it --device $(PORT) $(IDF_IMAGE) idf.py -p $(PORT) flash monitor

# Docker on macOS/Windows cannot reach USB, so flash from the host with esptool
# (`python3 -m pip install esptool`). Uses the offsets the build wrote to flash_args.
flash-host:
	@test -n "$(PORT)" || { echo "usage: make flash-host PORT=/dev/cu.usbmodem1101 (macOS) | COM5 (Windows) | /dev/ttyACM0 (Linux)"; exit 2; }
	cd firmware/build && python3 -m esptool --chip esp32c6 -p "$(PORT)" -b 460800 write_flash @flash_args

idf-shell:
	$(DOCKER_RUN) -it $(IDF_IMAGE) bash

host:
	cmake -S host -B $(HOST_BUILD) -G Ninja -DHAMD_SANITIZE=ON
	cmake --build $(HOST_BUILD)

test: host
	ctest --test-dir $(HOST_BUILD) --output-on-failure

sim: host
	$(HOST_BUILD)/sim/hamd-sim --check

i18n-check:
	python3 tools/i18n_gen.py check i18n/*.yml

fonts:
	python3 tools/gen_fonts.py generate

fonts-check:
	python3 tools/gen_fonts.py check

format:
	clang-format -i $(CXX_SOURCES)

format-check:
	clang-format --dry-run --Werror $(CXX_SOURCES)

tidy: host
	clang-tidy -p $(HOST_BUILD) --quiet $(TIDY_SOURCES)

cppcheck: host
	cppcheck --project=$(HOST_BUILD)/compile_commands.json --enable=warning,performance,portability \
		--inline-suppr --error-exitcode=1 --quiet \
		-i$(HOST_BUILD)/_deps --suppress='*:*/_deps/*' --suppress='*:*/ui/fonts/*' \
		--suppress=missingIncludeSystem

# Needs ha/requirements.txt installed (pip install -r ha/requirements.txt).
quirk-check:
	python3 tools/check_quirk.py

check: i18n-check fonts-check format-check test sim tidy cppcheck

clean:
	rm -rf build firmware/build firmware/build-release
