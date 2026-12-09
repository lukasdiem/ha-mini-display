#include "png.hpp"

#include <fcntl.h>
#include <unistd.h>
#include <algorithm>
#include <array>

#include <cstdio>
#include <vector>

namespace hamd::sim {

namespace {

uint32_t crc32(const uint8_t* data, std::size_t len, uint32_t crc = 0) {
    static const std::array<uint32_t, 256> kTable = [] {
        std::array<uint32_t, 256> t{};
        for (uint32_t n = 0; n < 256; ++n) {
            uint32_t c = n;
            for (int k = 0; k < 8; ++k) {
                c = (c & 1U) != 0 ? 0xEDB88320U ^ (c >> 1U) : c >> 1U;
            }
            t[n] = c;
        }
        return t;
    }();
    crc = ~crc;
    for (std::size_t i = 0; i < len; ++i) {
        crc = kTable[(crc ^ data[i]) & 0xFFU] ^ (crc >> 8U);
    }
    return ~crc;
}

void put32(std::vector<uint8_t>& v, uint32_t x) {
    v.push_back(static_cast<uint8_t>(x >> 24U));
    v.push_back(static_cast<uint8_t>(x >> 16U));
    v.push_back(static_cast<uint8_t>(x >> 8U));
    v.push_back(static_cast<uint8_t>(x));
}

void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    put32(out, static_cast<uint32_t>(data.size()));
    const std::size_t start = out.size();
    out.insert(out.end(), type, type + 4);
    out.insert(out.end(), data.begin(), data.end());
    put32(out, crc32(&out[start], out.size() - start));
}

}  // namespace

bool writePng(const std::string& path, std::span<const uint16_t> rgb565, uint32_t width, uint32_t height) {
    if (rgb565.size() < static_cast<std::size_t>(width) * height) {
        return false;
    }

    // Raw scanlines: filter byte 0 + RGB.
    std::vector<uint8_t> raw;
    raw.reserve(static_cast<std::size_t>(height) * (1 + (width * 3)));
    for (uint32_t y = 0; y < height; ++y) {
        raw.push_back(0);
        for (uint32_t x = 0; x < width; ++x) {
            const uint16_t p = rgb565[(static_cast<std::size_t>(y) * width) + x];
            const auto r = static_cast<uint8_t>(((p >> 11U) & 0x1FU) * 255U / 31U);
            const auto g = static_cast<uint8_t>(((p >> 5U) & 0x3FU) * 255U / 63U);
            const auto b = static_cast<uint8_t>((p & 0x1FU) * 255U / 31U);
            raw.insert(raw.end(), {r, g, b});
        }
    }

    // zlib stream with stored (uncompressed) deflate blocks.
    std::vector<uint8_t> z{0x78, 0x01};
    uint32_t a = 1;
    uint32_t b = 0;
    for (uint8_t byte : raw) {
        a = (a + byte) % 65521U;
        b = (b + a) % 65521U;
    }
    std::size_t pos = 0;
    while (pos < raw.size() || pos == 0) {
        const std::size_t n = std::min<std::size_t>(65535, raw.size() - pos);
        const bool last = pos + n >= raw.size();
        z.push_back(last ? 1 : 0);
        z.push_back(static_cast<uint8_t>(n & 0xFFU));
        z.push_back(static_cast<uint8_t>(n >> 8U));
        z.push_back(static_cast<uint8_t>(~n & 0xFFU));
        z.push_back(static_cast<uint8_t>((~n >> 8U) & 0xFFU));
        z.insert(z.end(), raw.begin() + static_cast<std::ptrdiff_t>(pos),
                 raw.begin() + static_cast<std::ptrdiff_t>(pos + n));
        pos += n;
        if (last) {
            break;
        }
    }
    put32(z, (b << 16U) | a);

    std::vector<uint8_t> png{0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::vector<uint8_t> ihdr;
    put32(ihdr, width);
    put32(ihdr, height);
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});  // 8-bit, truecolour, deflate, no filter, no interlace
    chunk(png, "IHDR", ihdr);
    chunk(png, "IDAT", z);
    chunk(png, "IEND", {});

    return writeFile(path, png);
}

bool writeFile(const std::string& path, std::span<const uint8_t> data) {
    // 0644, no following a symlink planted at the target.
    const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC | O_NOFOLLOW, 0644);
    if (fd < 0) {
        return false;
    }
    std::size_t done = 0;
    while (done < data.size()) {
        const ssize_t n = ::write(fd, data.data() + done, data.size() - done);
        if (n <= 0) {
            ::close(fd);
            return false;
        }
        done += static_cast<std::size_t>(n);
    }
    return ::close(fd) == 0;
}

}  // namespace hamd::sim
