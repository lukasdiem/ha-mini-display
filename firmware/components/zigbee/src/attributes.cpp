#include "hamd/zigbee/attributes.hpp"

namespace hamd::zigbee {

const Attribute* find(uint16_t attrId) {
    for (const Attribute& a : kAttributes) {
        if (a.id == attrId) {
            return &a;
        }
    }
    return nullptr;
}

std::size_t sizeOf(ZclType type) {
    return type == ZclType::Uint16 ? 2 : 1;
}

std::optional<int32_t> decode(const Attribute& attr, uint8_t zclType, std::span<const uint8_t> bytes) {
    if (zclType != static_cast<uint8_t>(attr.type) || bytes.size() < sizeOf(attr.type)) {
        return std::nullopt;
    }
    int32_t value = bytes[0];
    if (attr.type == ZclType::Uint16) {
        value |= static_cast<int32_t>(bytes[1]) << 8;
    }
    if (value < attr.min || value > attr.max) {
        return std::nullopt;
    }
    return value;
}

}  // namespace hamd::zigbee
