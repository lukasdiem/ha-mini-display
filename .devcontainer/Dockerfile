# Single source of truth for the ESP-IDF toolchain. `make`, CI and the VS Code
# devcontainer all use this image (tools/idf-image.sh reads the FROM line).
# Stay on the ESP-IDF line the Zigbee SDK supports (esp-zigbee-sdk recommends v5.5.x).
# Dependabot only proposes patch updates; move to a new minor/major deliberately.
FROM espressif/idf:v5.5.6@sha256:bf72fe7a15c22849a9a94147301165a545fb8905d97c176cf748e3e4614cac84
