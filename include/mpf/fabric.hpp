#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace mpf {

inline constexpr std::size_t max_endpoints = 16;
inline constexpr std::size_t max_queue_depth = 32;
using EndpointId = std::uint8_t;

struct Message {
    EndpointId source{};
    EndpointId destination{};
    std::uint64_t tag{};
    std::uint64_t payload{};
    friend constexpr bool operator==(const Message&, const Message&) = default;
};

enum class Status { ok, invalid_endpoint, offline, denied, full, invalid_configuration, exhausted };

// Single-owner, deterministic reference model. No concurrent calls or actual DMA.
class Fabric final {
public:
    explicit Fabric(std::size_t endpoints, std::size_t queue_depth);
    Fabric(const Fabric&) = delete;
    Fabric& operator=(const Fabric&) = delete;
    Fabric(Fabric&&) = delete;
    Fabric& operator=(Fabric&&) = delete;
    [[nodiscard]] bool valid() const noexcept { return valid_; }
    [[nodiscard]] Status set_online(EndpointId id, bool online) noexcept;
    [[nodiscard]] Status allow(EndpointId source, EndpointId destination, bool enabled) noexcept;
    // Sender identity is supplied by a trusted host adapter, not by message payload.
    [[nodiscard]] Status send(EndpointId source, EndpointId destination,
                              std::uint64_t tag, std::uint64_t payload) noexcept;
    [[nodiscard]] std::optional<Message> receive(EndpointId destination) noexcept;
    [[nodiscard]] std::optional<std::uint64_t> incarnation(EndpointId id) const noexcept;
    [[nodiscard]] std::size_t pending(EndpointId destination) const noexcept;
private:
    struct Queue {
        std::array<Message, max_queue_depth> messages{};
        std::size_t head{};
        std::size_t count{};
    };
    [[nodiscard]] bool contains(EndpointId id) const noexcept;
    void purge(EndpointId source, EndpointId destination, bool all_incident) noexcept;
    std::size_t endpoints_{};
    std::size_t depth_{};
    bool valid_{};
    std::array<bool, max_endpoints> online_{};
    std::array<std::uint64_t, max_endpoints> incarnations_{};
    std::array<std::array<bool, max_endpoints>, max_endpoints> allowed_{};
    std::array<Queue, max_endpoints> queues_{};
};

} // namespace mpf
