# One-command entry points. Firmware builds run in the pinned ESP-IDF Docker
# image, so the only requirement is Docker. Host targets (sim, tests) need
# cmake, ninja, a C++20 compiler and python3 with PyYAML.
#
#   make build        firmware (dev config)            -> firmware/build/
#   make build-release firmware with secure boot config, unsigned (CI signs it)
#   make sbom         SPDX SBOM of the release build; make sbom-check looks up known CVEs
#   make flash PORT=/dev/ttyACM0   flash + monitor (Linux; on macOS use a native idf.py)
#   make sim          render all screens in all languages -> build/screens/index.html
#   make test         host unit tests (ASan + UBSan)
#   make check        everything CI checks except the firmware build
#   make format       apply clang-format
#   make fonts        regenerate fonts after adding characters (needs node)

IDF_IMAGE := $(shell tools/idf-image.sh)
DOCKER_RUN := docker run --rm -v "$(CURDIR)":/project -w /project/firmware \
	-e HOME=/tmp -e IDF_COMPONENT_MANAGER=1 --user $(shell id -u):$(shell id -g)
HOST_BUILD := build/host
ESP_IDF_SBOM_VERSION := 1.5.0
CXX_SOURCES = $(shell git ls-files --cached --others --exclude-standard 'firmware/components/core/*.[ch]pp' 'firmware/components/ui/*.[ch]pp' \
	'firmware/components/apps/*.[ch]pp' 'firmware/components/board/*.[ch]pp' 'firmware/main/*.cpp' \
	'host/*.[ch]pp')
TIDY_SOURCES = $(filter %.cpp,$(filter-out firmware/components/board/% firmware/main/%,$(CXX_SOURCES)))

.PHONY: build build-release sbom sbom-check flash idf-shell host sim test check format format-check tidy cppcheck i18n-check fonts fonts-check clean

build:
	$(DOCKER_RUN) $(IDF_IMAGE) idf.py build

build-release:
	echo "CONFIG_BOOTLOADER_APP_SECURE_VERSION=$$(cat firmware/secure_version)" > firmware/sdkconfig.secure_version
	$(DOCKER_RUN) $(IDF_IMAGE) idf.py -B build-release \
		-D SDKCONFIG=build-release/sdkconfig \
		-D SDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.release;sdkconfig.secure_version" build

# SPDX SBOM of the release build (all ESP-IDF and managed components), via Espressif's esp-idf-sbom.
sbom:
	$(DOCKER_RUN) $(IDF_IMAGE) sh -c 'python -m venv /tmp/sbom && /tmp/sbom/bin/pip install --quiet esp-idf-sbom==$(ESP_IDF_SBOM_VERSION) && \
		/tmp/sbom/bin/esp-idf-sbom create build-release/project_description.json --output-file build-release/sbom.spdx'

# Known-vulnerability check of the SBOM against the NVD (needs network access).
sbom-check:
	$(DOCKER_RUN) $(IDF_IMAGE) sh -c 'python -m venv /tmp/sbom && /tmp/sbom/bin/pip install --quiet esp-idf-sbom==$(ESP_IDF_SBOM_VERSION) && \
		/tmp/sbom/bin/esp-idf-sbom check build-release/sbom.spdx'

flash:
	$(DOCKER_RUN) --device $(PORT) $(IDF_IMAGE) idf.py -p $(PORT) flash monitor

idf-shell:
	$(DOCKER_RUN) -it $(IDF_IMAGE) bash

host:
	cmake -S host -B $(HOST_BUILD) -G Ninja -DHAMD_SANITIZE=ON
	cmake --build $(HOST_BUILD)

test: host
	ctest --test-dir $(HOST_BUILD) --output-on-failure

sim: host
	$(HOST_BUILD)/sim/hamd-sim --out build/screens --check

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

check: i18n-check fonts-check format-check test sim tidy cppcheck

clean:
	rm -rf build firmware/build firmware/build-release
