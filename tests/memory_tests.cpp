#include "mpf/memory.hpp"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <random>

namespace {
void check(bool condition, int line) { if (!condition) { std::cerr << "Failure at " << line << '\n'; std::exit(1); } }
#define CHECK(...) check((__VA_ARGS__), __LINE__)
}
int main() {
    using namespace mpf;
    Memory mem;
    for (EndpointId i=0;i<3;++i) CHECK(mem.set_online(i,true)==MemoryStatus::ok);
    CHECK(!mem.allocate(0,0,0));
    CHECK(!mem.allocate(0,0,257));
    CHECK(!mem.allocate(3,0,1));
    const auto h=mem.allocate(0,0,256).value();
    CHECK(!mem.allocate(0,0,1));
    const std::array<std::uint8_t,2> data{19,42};
    std::array<std::uint8_t,2> out{7,7};
    CHECK(mem.read(1,h,0,out)==MemoryStatus::denied && out[0]==7 && out[1]==7);
    CHECK(mem.grant(1,h,2,Access::read_write)==MemoryStatus::denied);
    CHECK(mem.release(1,h)==MemoryStatus::denied);
    CHECK(mem.grant(0,h,1,Access::read)==MemoryStatus::ok);
    CHECK(mem.write(1,h,0,data)==MemoryStatus::denied);
    CHECK(mem.write(0,h,255,data)==MemoryStatus::bounds);
    CHECK(mem.write(0,h,std::numeric_limits<std::size_t>::max(),data)==MemoryStatus::bounds);
    CHECK(mem.write(0,h,254,data)==MemoryStatus::ok);
    CHECK(mem.read(1,h,254,out)==MemoryStatus::ok && out==data);
    CHECK(mem.grant(0,h,1,Access::write)==MemoryStatus::ok);
    CHECK(mem.read(1,h,254,out)==MemoryStatus::denied);
    CHECK(mem.write(1,h,0,data)==MemoryStatus::ok);
    CHECK(mem.set_online(1,false)==MemoryStatus::ok);
    CHECK(mem.set_online(1,true)==MemoryStatus::ok);
    CHECK(mem.write(1,h,0,data)==MemoryStatus::denied);
    CHECK(mem.set_online(0,false)==MemoryStatus::ok);
    CHECK(mem.set_online(0,true)==MemoryStatus::ok);
    const auto h2=mem.allocate(0,0,256).value();
    CHECK(h2.generation>h.generation);
    CHECK(mem.read(0,h,0,out)==MemoryStatus::stale);
    CHECK(mem.read(0,h2,0,out)==MemoryStatus::ok && out==std::array<std::uint8_t,2>{0,0});
    CHECK(mem.grant(0,h2,1,Access::read_write)==MemoryStatus::ok);
    std::array<std::uint8_t,256> oracle{};
    std::mt19937 rng(1234);
    for (unsigned i=0;i<50000;++i) {
        const auto offset=static_cast<std::size_t>(rng()%300U);
        const auto len=static_cast<std::size_t>(rng()%9U);
        std::array<std::uint8_t,8> buffer{};
        buffer.fill(static_cast<std::uint8_t>(rng()));
        const bool in_range=len!=0 && offset<=256 && len<=256-offset;
        const bool write=(rng()%2U)==0;
        if (write) {
            CHECK(mem.write(1,h2,offset,std::span(buffer).first(len))==(in_range?MemoryStatus::ok:MemoryStatus::bounds));
            if (in_range) for (std::size_t j=0;j<len;++j) oracle[offset+j]=buffer[j];
        } else {
            const auto before=buffer;
            CHECK(mem.read(1,h2,offset,std::span(buffer).first(len))==(in_range?MemoryStatus::ok:MemoryStatus::bounds));
            if (in_range) for (std::size_t j=0;j<len;++j) CHECK(buffer[j]==oracle[offset+j]);
            else CHECK(buffer==before);
        }
        std::array<std::uint8_t,256> snapshot{};
        CHECK(mem.read(0,h2,0,snapshot)==MemoryStatus::ok && snapshot==oracle);
    }
    CHECK(mem.release(0,h2)==MemoryStatus::ok);
    CHECK(mem.read(0,h2,0,out)==MemoryStatus::stale);
    for (std::uint8_t i=0;i<memory_window_count;++i) CHECK(mem.allocate(0,i,1).has_value());
    CHECK(!mem.allocate(0,16,1));
    std::cout << "Memory: 50000 operations against independent byte-array oracle\n";
}
