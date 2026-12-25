#include "mpf/memory.hpp"
#include <algorithm>
#include <limits>

namespace mpf {
MemoryStatus Memory::set_online(EndpointId id, bool online) noexcept {
    if (id >= max_endpoints) return MemoryStatus::invalid;
    if (!online) {
        for (auto& window : windows_) {
            window.permissions[id] = Access::none;
            if (window.size != 0 && window.owner == id) {
                const auto generation = window.generation;
                window = {};
                window.generation = generation;
            }
        }
    }
    online_[id] = online;
    return MemoryStatus::ok;
}
std::optional<WindowHandle> Memory::allocate(EndpointId owner, std::uint8_t slot, std::size_t size) noexcept {
    if (owner >= max_endpoints || !online_[owner] || slot >= memory_window_count || size == 0 || size > memory_window_size) return std::nullopt;
    auto& w = windows_[slot];
    if (w.size != 0 || w.generation == std::numeric_limits<std::uint64_t>::max()) return std::nullopt;
    ++w.generation;
    w.owner = owner;
    w.size = size;
    return WindowHandle{slot, w.generation};
}
MemoryStatus Memory::check(EndpointId caller, WindowHandle handle) const noexcept {
    if (caller >= max_endpoints || handle.slot >= memory_window_count || handle.generation == 0) return MemoryStatus::invalid;
    if (!online_[caller]) return MemoryStatus::offline;
    const auto& w = windows_[handle.slot];
    if (w.size == 0 || w.generation != handle.generation) return MemoryStatus::stale;
    return MemoryStatus::ok;
}
MemoryStatus Memory::release(EndpointId owner, WindowHandle handle) noexcept {
    const auto result = check(owner, handle);
    if (result != MemoryStatus::ok) return result;
    auto& w = windows_[handle.slot];
    if (w.owner != owner) return MemoryStatus::denied;
    const auto generation = w.generation;
    w = {};
    w.generation = generation;
    return MemoryStatus::ok;
}
MemoryStatus Memory::grant(EndpointId owner, WindowHandle handle, EndpointId peer, Access access) noexcept {
    const auto result = check(owner, handle);
    if (result != MemoryStatus::ok) return result;
    if (peer >= max_endpoints || peer == owner || static_cast<unsigned>(access) > static_cast<unsigned>(Access::read_write)) return MemoryStatus::invalid;
    auto& w = windows_[handle.slot];
    if (w.owner != owner) return MemoryStatus::denied;
    if (access != Access::none && !online_[peer]) return MemoryStatus::offline;
    w.permissions[peer] = access;
    return MemoryStatus::ok;
}
MemoryStatus Memory::authorize(EndpointId caller, WindowHandle handle, std::size_t offset, std::size_t length, Access access) const noexcept {
    const auto result = check(caller, handle);
    if (result != MemoryStatus::ok) return result;
    const auto& w = windows_[handle.slot];
    if (caller != w.owner && (static_cast<unsigned>(w.permissions[caller]) & static_cast<unsigned>(access)) == 0) return MemoryStatus::denied;
    if (length == 0 || offset > w.size || length > w.size - offset) return MemoryStatus::bounds;
    return MemoryStatus::ok;
}
MemoryStatus Memory::read(EndpointId caller, WindowHandle handle, std::size_t offset, std::span<std::uint8_t> out) const noexcept {
    const auto result = authorize(caller, handle, offset, out.size(), Access::read);
    if (result == MemoryStatus::ok) std::copy_n(windows_[handle.slot].bytes.data() + offset, out.size(), out.begin());
    return result;
}
MemoryStatus Memory::write(EndpointId caller, WindowHandle handle, std::size_t offset, std::span<const std::uint8_t> data) noexcept {
    const auto result = authorize(caller, handle, offset, data.size(), Access::write);
    if (result == MemoryStatus::ok) std::copy(data.begin(), data.end(), windows_[handle.slot].bytes.data() + offset);
    return result;
}
} // namespace mpf
