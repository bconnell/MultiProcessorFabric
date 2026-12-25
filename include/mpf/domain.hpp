#pragma once

#include "mpf/memory.hpp"
#include "mpf/session.hpp"

namespace mpf {

// Single-owner reference domain: exactly one host-controlled endpoint lifecycle
// governs both message queues and memory windows. No concurrent callers, physical
// DMA, or peer authentication is provided by the reference model.
class EndpointDomain final {
public:
    EndpointDomain(std::size_t endpoints, std::size_t queue_depth)
        : fabric_(endpoints, queue_depth) {}

    [[nodiscard]] bool valid() const noexcept { return fabric_.valid(); }
    [[nodiscard]] Status set_online(EndpointId id, bool online) noexcept {
        const auto status = fabric_.set_online(id, online);
        if (status != Status::ok) return status;
        // Fabric validates id < max_endpoints before success. Memory's
        // set_online has no other failure path and no allocation.
        static_cast<void>(memory_.set_online(id, online));
        return Status::ok;
    }
    [[nodiscard]] Status allow(EndpointId from, EndpointId to, bool enabled) noexcept {
        return fabric_.allow(from, to, enabled);
    }
    [[nodiscard]] Status send(EndpointId from, EndpointId to, std::uint64_t tag, std::uint64_t payload) noexcept {
        return fabric_.send(from, to, tag, payload);
    }
    [[nodiscard]] std::optional<Message> receive(EndpointId id) noexcept { return fabric_.receive(id); }
    [[nodiscard]] std::size_t pending(EndpointId id) const noexcept { return fabric_.pending(id); }
    [[nodiscard]] SessionStatus open(Receiver& receiver, Capabilities local, Capabilities peer, std::uint64_t epoch) const noexcept {
        return receiver.open(local, peer, epoch, fabric_);
    }
    [[nodiscard]] SessionStatus accept(Receiver& receiver, EndpointId trusted_source, std::span<const std::uint8_t> bytes) noexcept {
        return receiver.accept(trusted_source, bytes, fabric_);
    }
    [[nodiscard]] std::optional<WindowHandle> allocate(EndpointId owner, std::uint8_t slot, std::size_t size) noexcept {
        return memory_.allocate(owner, slot, size);
    }
    [[nodiscard]] MemoryStatus release(EndpointId owner, WindowHandle handle) noexcept {
        return memory_.release(owner, handle);
    }
    [[nodiscard]] MemoryStatus grant(EndpointId owner, WindowHandle handle, EndpointId peer, Access access) noexcept {
        return memory_.grant(owner, handle, peer, access);
    }
    [[nodiscard]] MemoryStatus read(EndpointId caller, WindowHandle handle, std::size_t offset, std::span<std::uint8_t> out) const noexcept {
        return memory_.read(caller, handle, offset, out);
    }
    [[nodiscard]] MemoryStatus write(EndpointId caller, WindowHandle handle, std::size_t offset, std::span<const std::uint8_t> data) noexcept {
        return memory_.write(caller, handle, offset, data);
    }
private:
    Fabric fabric_;
    Memory memory_;
};

} // namespace mpf
