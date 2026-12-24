# Single source of truth for the ESP-IDF toolchain. `make`, CI and the VS Code
# devcontainer all use this image (tools/idf-image.sh reads the FROM line).
# Stay on the ESP-IDF line the Zigbee SDK supports (esp-zigbee-sdk recommends v5.5.x).
# Dependabot only proposes patch updates; move to a new minor/major deliberately.
FROM espressif/idf:v5.5.7@sha256:aa17bee083eb2dddc80b9e42303da1b37c2339cec539fcb38ebf32c5c3e5cafe
