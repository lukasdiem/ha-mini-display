#pragma once

#include <cstdint>
#include <span>
#include <string>

namespace hamd::sim {

// Writes an RGB565 framebuffer as an 8-bit RGB PNG. No external library:
// the image data is stored uncompressed, which is fine for 172x320 screenshots.
// Creates or replaces a file with mode 0644 (never follows a symlink at path).
bool writeFile(const std::string& path, std::span<const uint8_t> data);

bool writePng(const std::string& path, std::span<const uint16_t> rgb565, uint32_t width, uint32_t height);

}  // namespace hamd::sim
