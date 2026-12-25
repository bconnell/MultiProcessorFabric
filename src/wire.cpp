#include "mpf/wire.hpp"

namespace mpf {
namespace {
constexpr bool valid_pair(EndpointId source, EndpointId destination) noexcept {
    return source < max_endpoints && destination < max_endpoints && source != destination;
}
void put64(Frame& frame, std::size_t offset, std::uint64_t value) noexcept {
    for (std::size_t i = 0; i < 8; ++i)
        frame[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
std::uint64_t get64(std::span<const std::uint8_t> frame, std::size_t offset) noexcept {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < 8; ++i)
        value |= static_cast<std::uint64_t>(frame[offset + i]) << (8 * i);
    return value;
}
} // namespace
std::optional<Frame> encode(const Message& message) noexcept {
    if (!valid_pair(message.source, message.destination)) return std::nullopt;
    Frame frame{'M', 'P', 'F', 1, message.source, message.destination, 0, 0};
    put64(frame, 8, message.tag);
    put64(frame, 16, message.payload);
    return frame;
}
std::optional<Message> decode(std::span<const std::uint8_t> frame) noexcept {
    if (frame.size() != wire_size || frame[0] != 'M' || frame[1] != 'P' ||
        frame[2] != 'F' || frame[3] != 1 || frame[6] != 0 || frame[7] != 0 ||
        !valid_pair(frame[4], frame[5])) return std::nullopt;
    return Message{frame[4], frame[5], get64(frame, 8), get64(frame, 16)};
}
} // namespace mpf
