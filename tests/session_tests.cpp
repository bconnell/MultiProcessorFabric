#include "mpf/session.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
void check(bool condition, int line) { if (!condition) { std::cerr << "Failure at " << line << '\n'; std::exit(1); } }
#define CHECK(...) check((__VA_ARGS__), __LINE__)
}
int main() {
    using namespace mpf;
    constexpr std::array<std::uint8_t, 9> golden{'1','2','3','4','5','6','7','8','9'};
    CHECK(crc32(golden) == 0xcbf43926U);
    CHECK(!compatible({}, {3,4,1}));
    CHECK(!compatible({}, {2,2,0}));
    CHECK(compatible({}, {1,3,3}));
    Fabric fabric(3,1);
    CHECK(fabric.set_online(0,true) == Status::ok);
    CHECK(fabric.set_online(1,true) == Status::ok);
    CHECK(fabric.allow(0,1,true) == Status::ok);
    Receiver receiver(0,1);
    const Message msg{0,1,77,1234};
    const auto f0 = pack_session(msg,1,0).value();
    const auto f1 = pack_session(msg,1,1).value();
    CHECK(!pack_session(msg,0,0));
    CHECK(!pack_session(msg,1,std::numeric_limits<std::uint64_t>::max()));
    CHECK(receiver.accept(0,f0,fabric) == SessionStatus::inactive);
    CHECK(receiver.open({}, {1,1,1},1,fabric) == SessionStatus::incompatible);
    CHECK(receiver.open({}, {},1,fabric) == SessionStatus::ok);
    CHECK(receiver.accept(1,f0,fabric) == SessionStatus::identity);
    CHECK(receiver.accept(0,pack_session({0,2,77,1234},1,0).value(),fabric) == SessionStatus::identity);
    CHECK(receiver.accept(0,f1,fabric) == SessionStatus::sequence);
    for (std::size_t i=0; i<f0.size(); ++i) {
        for (unsigned bit=0; bit<8; ++bit) {
            auto damaged=f0;
            damaged[i] ^= static_cast<std::uint8_t>(1U << bit);
            CHECK(receiver.accept(0,damaged,fabric) == SessionStatus::corrupt);
        }
    }
    for (std::size_t i=0; i<f0.size(); ++i)
        CHECK(receiver.accept(0,std::span(f0).first(i),fabric) == SessionStatus::corrupt);
    CHECK(receiver.next_sequence() == 0 && fabric.pending(1) == 0);
    CHECK(receiver.accept(0,f0,fabric) == SessionStatus::ok);
    CHECK(receiver.accept(0,f0,fabric) == SessionStatus::sequence);
    CHECK(receiver.accept(0,f1,fabric) == SessionStatus::backpressure);
    CHECK(receiver.next_sequence() == 1);
    CHECK(fabric.receive(1) == msg);
    CHECK(receiver.accept(0,f1,fabric) == SessionStatus::ok);
    CHECK(fabric.receive(1) == msg);
    CHECK(fabric.allow(0,1,false) == Status::ok);
    CHECK(receiver.accept(0,pack_session(msg,1,2).value(),fabric) == SessionStatus::rejected);
    CHECK(receiver.next_sequence() == 2);
    CHECK(fabric.set_online(1,false) == Status::ok);
    CHECK(fabric.set_online(1,true) == Status::ok);
    CHECK(fabric.allow(0,1,true) == Status::ok);
    CHECK(receiver.accept(0,pack_session(msg,1,2).value(),fabric) == SessionStatus::stale);
    CHECK(receiver.open({}, {},1,fabric) == SessionStatus::stale);
    CHECK(receiver.open({}, {},2,fabric) == SessionStatus::ok);
    CHECK(receiver.accept(0,f0,fabric) == SessionStatus::stale);
    for (std::uint64_t n=0;n<10000;++n) {
        const Message item{0,1,n,n^0x12345678U};
        CHECK(receiver.accept(0,pack_session(item,2,n).value(),fabric) == SessionStatus::ok);
        CHECK(fabric.receive(1) == item);
    }
    Fabric other(3,1);
    CHECK(other.set_online(0,true) == Status::ok);
    CHECK(other.set_online(1,true) == Status::ok);
    CHECK(other.allow(0,1,true) == Status::ok);
    receiver.close();
    CHECK(receiver.open({}, {},3,other) == SessionStatus::stale);
    CHECK(receiver.open({}, {},3,fabric) == SessionStatus::ok);
    std::cout << "Session: 352 single-bit corruptions, 44 truncations, 10000 ordered deliveries\n";
}
