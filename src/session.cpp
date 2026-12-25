#include "mpf/session.hpp"
#include <algorithm>

namespace mpf {
namespace {
constexpr std::size_t crc_offset = session_frame_size - 4;
void put(SessionFrame& frame, std::size_t offset, std::uint64_t value, std::size_t count) noexcept {
    for (std::size_t i = 0; i < count; ++i) frame[offset + i] = static_cast<std::uint8_t>(value >> (8 * i));
}
std::uint64_t get(std::span<const std::uint8_t> frame, std::size_t offset, std::size_t count) noexcept {
    std::uint64_t value = 0;
    for (std::size_t i = 0; i < count; ++i) value |= static_cast<std::uint64_t>(frame[offset + i]) << (8 * i);
    return value;
}
}
std::uint32_t crc32(std::span<const std::uint8_t> data) noexcept {
    std::uint32_t crc = 0xffffffffU;
    for (const auto byte : data) {
        crc ^= byte;
        for (unsigned bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1U) ? 0xedb88320U : 0U);
    }
    return ~crc;
}
bool compatible(Capabilities a, Capabilities b) noexcept {
    return a.min_version <= 2 && a.max_version >= 2 && b.min_version <= 2 && b.max_version >= 2 &&
        (a.features & b.features & feature_crc_sequence) != 0;
}
std::optional<SessionFrame> pack_session(const Message& message, std::uint64_t epoch, std::uint64_t sequence) noexcept {
    const auto encoded = encode(message);
    if (!encoded || epoch == 0 || sequence == std::numeric_limits<std::uint64_t>::max()) return std::nullopt;
    SessionFrame frame{};
    std::copy(encoded->begin(), encoded->end(), frame.begin());
    frame[3] = 2;
    put(frame, 24, epoch, 8);
    put(frame, 32, sequence, 8);
    put(frame, crc_offset, crc32(std::span<const std::uint8_t>(frame).first(crc_offset)), 4);
    return frame;
}
Receiver::Receiver(EndpointId source, EndpointId destination) noexcept : source_(source), destination_(destination) {}
SessionStatus Receiver::open(Capabilities local, Capabilities peer, std::uint64_t epoch, const Fabric& fabric) noexcept {
    if (source_ >= max_endpoints || destination_ >= max_endpoints || source_ == destination_ || epoch == 0) return SessionStatus::invalid;
    if (!compatible(local, peer)) return SessionStatus::incompatible;
    if ((fabric_ && fabric_ != &fabric) || epoch <= epoch_) return SessionStatus::stale;
    const auto source_incarnation = fabric.incarnation(source_);
    const auto destination_incarnation = fabric.incarnation(destination_);
    if (!source_incarnation || !destination_incarnation) return SessionStatus::rejected;
    source_incarnation_ = *source_incarnation;
    destination_incarnation_ = *destination_incarnation;
    fabric_ = &fabric;
    epoch_ = epoch;
    next_ = 0;
    active_ = true;
    return SessionStatus::ok;
}
SessionStatus Receiver::accept(EndpointId trusted_source, std::span<const std::uint8_t> bytes, Fabric& fabric) noexcept {
    if (!active_) return SessionStatus::inactive;
    if (fabric_ != &fabric || fabric.incarnation(source_) != source_incarnation_ ||
        fabric.incarnation(destination_) != destination_incarnation_) return SessionStatus::stale;
    if (trusted_source != source_) return SessionStatus::identity;
    if (bytes.size() != session_frame_size || bytes[3] != 2 || get(bytes, crc_offset, 4) != crc32(bytes.first(crc_offset))) return SessionStatus::corrupt;
    Frame inner{};
    std::copy_n(bytes.begin(), wire_size, inner.begin());
    inner[3] = 1;
    const auto message = decode(inner);
    if (!message) return SessionStatus::corrupt;
    if (message->source != source_ || message->destination != destination_) return SessionStatus::identity;
    if (get(bytes, 24, 8) != epoch_) return SessionStatus::stale;
    if (next_ == std::numeric_limits<std::uint64_t>::max()) return SessionStatus::exhausted;
    if (get(bytes, 32, 8) != next_) return SessionStatus::sequence;
    const auto status = fabric.send(source_, destination_, message->tag, message->payload);
    if (status == Status::full) return SessionStatus::backpressure;
    if (status != Status::ok) return SessionStatus::rejected;
    ++next_;
    return SessionStatus::ok;
}
} // namespace mpf
