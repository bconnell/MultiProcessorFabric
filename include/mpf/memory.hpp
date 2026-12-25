#pragma once
#include "mpf/fabric.hpp"
#include <span>

namespace mpf {
inline constexpr std::size_t memory_window_size = 256;
inline constexpr std::size_t memory_window_count = 16;
enum class MemoryStatus { ok, invalid, offline, denied, bounds, occupied, stale, exhausted };
enum class Access : std::uint8_t { none, read, write, read_write };
struct WindowHandle { std::uint8_t slot{}; std::uint64_t generation{}; };
// Trusted, single-owner reference model. Accessors accept authenticated identities
// from the host; no physical DMA, concurrent access or hardware coherence.
class Memory final {
public:
    [[nodiscard]] MemoryStatus set_online(EndpointId id, bool online) noexcept;
    [[nodiscard]] std::optional<WindowHandle> allocate(EndpointId owner, std::uint8_t slot, std::size_t size) noexcept;
    [[nodiscard]] MemoryStatus release(EndpointId owner, WindowHandle handle) noexcept;
    [[nodiscard]] MemoryStatus grant(EndpointId owner, WindowHandle handle, EndpointId peer, Access access) noexcept;
    [[nodiscard]] MemoryStatus read(EndpointId caller, WindowHandle handle, std::size_t offset, std::span<std::uint8_t> out) const noexcept;
    [[nodiscard]] MemoryStatus write(EndpointId caller, WindowHandle handle, std::size_t offset, std::span<const std::uint8_t> data) noexcept;
private:
    struct Window {
        std::array<std::uint8_t, memory_window_size> bytes{};
        std::array<Access, max_endpoints> permissions{};
        std::uint64_t generation{};
        std::size_t size{};
        EndpointId owner{};
    };
    [[nodiscard]] MemoryStatus check(EndpointId caller, WindowHandle handle) const noexcept;
    [[nodiscard]] MemoryStatus authorize(EndpointId caller, WindowHandle handle, std::size_t offset, std::size_t length, Access access) const noexcept;
    std::array<bool, max_endpoints> online_{};
    std::array<Window, memory_window_count> windows_{};
};
} // namespace mpf
