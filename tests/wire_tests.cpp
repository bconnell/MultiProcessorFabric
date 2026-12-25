#include "mpf/wire.hpp"
#include <array>
#include <cstdlib>
#include <iostream>
#include <random>

namespace {
void require(bool value, const char* reason) {
    if (!value) { std::cerr << reason << '\n'; std::exit(EXIT_FAILURE); }
}
}
int main() {
    constexpr mpf::Message example{1, 2, 0x0102030405060708ULL, 0x1122334455667788ULL};
    constexpr mpf::Frame expected{'M','P','F',1,1,2,0,0,8,7,6,5,4,3,2,1,0x88,0x77,0x66,0x55,0x44,0x33,0x22,0x11};
    require(mpf::encode(example)==expected && mpf::decode(expected)==example,"golden wire vector");
    for (std::size_t size=0;size<expected.size();++size)
        require(!mpf::decode(std::span(expected).first(size)),"truncated frame");
    std::array<std::uint8_t,25> oversized{};
    require(!mpf::decode(oversized),"oversized frame");
    for(std::size_t i:std::array<std::size_t,6>{0,1,2,3,6,7}) {
        for(unsigned value=0;value<256;++value) {
            if(value==expected[i]) continue;
            auto corrupt=expected;corrupt[i]=static_cast<std::uint8_t>(value);
            require(!mpf::decode(corrupt),"invalid fixed header");
        }
    }
    for(unsigned a=0;a<256;++a) for(unsigned b=0;b<256;++b) {
        const auto source=static_cast<mpf::EndpointId>(a), destination=static_cast<mpf::EndpointId>(b);
        auto frame=expected;frame[4]=source;frame[5]=destination;
        const bool valid=a<mpf::max_endpoints && b<mpf::max_endpoints && a!=b;
        require(mpf::decode(frame).has_value()==valid,"all 65536 endpoint pairs decode");
        require(mpf::encode({source,destination,0,0}).has_value()==valid,"all 65536 endpoint pairs encode");
    }
    std::mt19937_64 rng(0x4d5046ULL);
    for(std::size_t i=0;i<10000;++i) {
        const mpf::Message message{0,15,rng(),rng()};
        const auto encoded=mpf::encode(message);
        require(encoded && mpf::decode(*encoded)==message,"roundtrip");
    }
    std::cout << "golden vector, malformed headers, 65536 endpoint pairs, 10000 roundtrips passed\n";
}
