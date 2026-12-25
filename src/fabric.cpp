#include "mpf/fabric.hpp"
#include <limits>

namespace mpf {

Fabric::Fabric(std::size_t endpoints, std::size_t queue_depth) {
    valid_ = endpoints >= 2 && endpoints <= max_endpoints &&
             queue_depth >= 1 && queue_depth <= max_queue_depth;
    if (valid_) {
        endpoints_ = endpoints;
        depth_ = queue_depth;
    }
}

bool Fabric::contains(EndpointId id) const noexcept {
    return valid_ && static_cast<std::size_t>(id) < endpoints_;
}

Status Fabric::set_online(EndpointId id, bool online) noexcept {
    if (!valid_) return Status::invalid_configuration;
    if (!contains(id)) return Status::invalid_endpoint;
    if (online && incarnations_[id] == std::numeric_limits<std::uint64_t>::max()) return Status::exhausted;
    if (!online) {
        if (online_[id]) ++incarnations_[id];
        // Reset removes all incident messages and permissions. Reauthorization is explicit.
        purge(id, id, true);
        for (std::size_t n = 0; n < endpoints_; ++n) {
            allowed_[id][n] = false;
            allowed_[n][id] = false;
        }
    }
    online_[id] = online;
    return Status::ok;
}

Status Fabric::allow(EndpointId source, EndpointId destination, bool enabled) noexcept {
    if (!valid_) return Status::invalid_configuration;
    if (!contains(source) || !contains(destination) || source == destination)
        return Status::invalid_endpoint;
    if (enabled && (!online_[source] || !online_[destination])) return Status::offline;
    allowed_[source][destination] = enabled;
    if (!enabled) purge(source, destination, false);
    return Status::ok;
}

Status Fabric::send(EndpointId source, EndpointId destination,
                    std::uint64_t tag, std::uint64_t payload) noexcept {
    if (!valid_) return Status::invalid_configuration;
    if (!contains(source) || !contains(destination) || source == destination)
        return Status::invalid_endpoint;
    if (!online_[source] || !online_[destination]) return Status::offline;
    if (!allowed_[source][destination]) return Status::denied;
    auto& q = queues_[destination];
    if (q.count == depth_) return Status::full;
    q.messages[(q.head + q.count) % depth_] = Message{source, destination, tag, payload};
    ++q.count;
    return Status::ok;
}

std::optional<Message> Fabric::receive(EndpointId destination) noexcept {
    if (!contains(destination) || !online_[destination]) return std::nullopt;
    auto& q = queues_[destination];
    if (q.count == 0) return std::nullopt;
    const auto message = q.messages[q.head];
    q.messages[q.head] = {};
    q.head = (q.head + 1) % depth_;
    --q.count;
    return message;
}

std::optional<std::uint64_t> Fabric::incarnation(EndpointId id) const noexcept {
    if (!contains(id) || !online_[id]) return std::nullopt;
    return incarnations_[id];
}

std::size_t Fabric::pending(EndpointId destination) const noexcept {
    return contains(destination) ? queues_[destination].count : 0;
}

void Fabric::purge(EndpointId source, EndpointId destination, bool all_incident) noexcept {
    for (std::size_t n = 0; n < endpoints_; ++n) {
        if (!all_incident && n != destination) continue;
        auto& q = queues_[n];
        Queue retained{};
        for (std::size_t i = 0; i < q.count; ++i) {
            const auto& message = q.messages[(q.head + i) % depth_];
            const bool remove = all_incident
                ? message.source == source || message.destination == source
                : message.source == source && message.destination == destination;
            if (!remove) retained.messages[retained.count++] = message;
        }
        q = retained;
    }
}

} // namespace mpf
