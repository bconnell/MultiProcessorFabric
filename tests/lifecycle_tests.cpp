#include "mpf/domain.hpp"
#include <array>
#include <cstdlib>
#include <iostream>

namespace {
void check(bool condition, int line) {
    if (!condition) { std::cerr << "Lifecycle failure at " << line << '\n'; std::exit(1); }
}
#define CHECK(...) check((__VA_ARGS__), __LINE__)
}

int main() {
    using namespace mpf;
    EndpointDomain invalid(1, 1);
    CHECK(invalid.set_online(0, true) == Status::invalid_configuration);
    CHECK(!invalid.allocate(0, 0, 1));
    EndpointDomain domain(3, 2);
    CHECK(domain.set_online(3, true) == Status::invalid_endpoint);
    CHECK(!domain.allocate(3, 0, 1));
    for (EndpointId id = 0; id < 3; ++id) CHECK(domain.set_online(id, true) == Status::ok);
    CHECK(domain.allow(0, 1, true) == Status::ok);
    CHECK(domain.allow(2, 1, true) == Status::ok);
    const auto a = domain.allocate(0, 0, 2).value();
    const auto b = domain.allocate(2, 1, 2).value();
    const std::array<std::uint8_t, 2> data{23, 19};
    std::array<std::uint8_t, 2> output{};
    CHECK(domain.write(0, a, 0, data) == MemoryStatus::ok);
    CHECK(domain.write(2, b, 0, data) == MemoryStatus::ok);
    CHECK(domain.grant(0, a, 1, Access::read_write) == MemoryStatus::ok);
    CHECK(domain.grant(2, b, 0, Access::read) == MemoryStatus::ok);
    Receiver first(0, 1), unrelated(2, 1);
    CHECK(domain.open(first, {}, {}, 1) == SessionStatus::ok);
    CHECK(domain.open(unrelated, {}, {}, 1) == SessionStatus::ok);
    const auto frame = pack_session({0, 1, 1, 42}, 1, 0).value();
    const auto other = pack_session({2, 1, 2, 43}, 1, 0).value();
    CHECK(domain.accept(first, 0, frame) == SessionStatus::ok);
    CHECK(domain.accept(unrelated, 2, other) == SessionStatus::ok);
    CHECK(domain.set_online(0, false) == Status::ok);
    CHECK(domain.pending(1) == 1);
    CHECK(domain.receive(1) == Message{2, 1, 2, 43});
    CHECK(domain.accept(first, 0, frame) == SessionStatus::stale);
    CHECK(domain.read(1, a, 0, output) == MemoryStatus::stale);
    CHECK(domain.read(0, b, 0, output) == MemoryStatus::offline);
    CHECK(domain.read(2, b, 0, output) == MemoryStatus::ok && output == data);
    CHECK(domain.set_online(0, true) == Status::ok);
    CHECK(domain.read(0, b, 0, output) == MemoryStatus::denied);
    CHECK(domain.accept(first, 0, frame) == SessionStatus::stale);
    CHECK(domain.open(first, {}, {}, 1) == SessionStatus::stale);
    CHECK(domain.open(first, {}, {}, 2) == SessionStatus::ok);
    CHECK(domain.accept(first, 0, pack_session({0, 1, 1, 42}, 2, 0).value()) == SessionStatus::rejected);
    const auto a2 = domain.allocate(0, 0, 2).value();
    CHECK(a2.generation > a.generation);
    CHECK(domain.read(0, a2, 0, output) == MemoryStatus::ok && output == std::array<std::uint8_t, 2>{});
    CHECK(domain.read(1, a2, 0, output) == MemoryStatus::denied);
    CHECK(domain.set_online(0, true) == Status::ok);
    CHECK(domain.read(0, a2, 0, output) == MemoryStatus::ok);
    CHECK(domain.accept(unrelated, 2, pack_session({2, 1, 3, 44}, 1, 1).value()) == SessionStatus::ok);
    EndpointDomain different(3, 2);
    CHECK(different.set_online(0, true) == Status::ok);
    CHECK(different.set_online(1, true) == Status::ok);
    CHECK(different.open(first, {}, {}, 3) == SessionStatus::stale);
    first.close();
    CHECK(different.open(first, {}, {}, 4) == SessionStatus::stale);
    CHECK(domain.open(first, {}, {}, 3) == SessionStatus::ok);
    std::cout << "Integrated endpoint reset, memory isolation, session and queue contract passed\n";
}
