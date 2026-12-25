#pragma once

#include "mpf/wire.hpp"
#include <limits>

namespace mpf {
inline constexpr std::size_t session_frame_size = 44;
inline constexpr std::uint32_t feature_crc_sequence = 1;
using SessionFrame = std::array<std::uint8_t, session_frame_size>;
struct Capabilities {
    std::uint16_t min_version{2};
    std::uint16_t max_version{2};
    std::uint32_t features{feature_crc_sequence};
};
enum class SessionStatus { ok, incompatible, invalid, stale, inactive, corrupt, identity, sequence, backpressure, rejected, exhausted };
[[nodiscard]] std::uint32_t crc32(std::span<const std::uint8_t> data) noexcept;
[[nodiscard]] bool compatible(Capabilities a, Capabilities b) noexcept;
[[nodiscard]] std::optional<SessionFrame> pack_session(const Message& message,
    std::uint64_t epoch, std::uint64_t sequence) noexcept;
// Single directed link. The trusted adapter supplies peer identity and monotonically
// increasing epochs. CRC detects accidental corruption; it is not authentication.
class Receiver final {
public:
    Receiver(EndpointId source, EndpointId destination) noexcept;
    Receiver(const Receiver&) = delete;
    Receiver& operator=(const Receiver&) = delete;
    Receiver(Receiver&&) = delete;
    Receiver& operator=(Receiver&&) = delete;
    [[nodiscard]] SessionStatus open(Capabilities local, Capabilities peer, std::uint64_t epoch, const Fabric& fabric) noexcept;
    void close() noexcept { active_ = false; }
    [[nodiscard]] SessionStatus accept(EndpointId trusted_source,
        std::span<const std::uint8_t> bytes, Fabric& fabric) noexcept;
    [[nodiscard]] std::uint64_t next_sequence() const noexcept { return next_; }
private:
    EndpointId source_;
    EndpointId destination_;
    std::uint64_t epoch_{};
    std::uint64_t next_{};
    std::uint64_t source_incarnation_{};
    std::uint64_t destination_incarnation_{};
    const Fabric* fabric_{};
    bool active_{};
};
} // namespace mpf
