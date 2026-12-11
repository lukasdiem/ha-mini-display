#!/bin/sh
# Prints the pinned ESP-IDF image (tag@digest) from .devcontainer/Dockerfile.
set -eu
sed -n 's/^FROM[[:space:]]\{1,\}\([^[:space:]]*\).*/\1/p' "$(dirname "$0")/../.devcontainer/Dockerfile" | head -n 1
