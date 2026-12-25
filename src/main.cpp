#include "mpf/fabric.hpp"
#include "mpf/wire.hpp"
#include <iostream>

int main() {
    mpf::Fabric fabric(3, 4);
    for (mpf::EndpointId id = 0; id < 3; ++id) {
        if (fabric.set_online(id, true) != mpf::Status::ok) return 1;
    }
    if (fabric.allow(0, 1, true) != mpf::Status::ok ||
        fabric.allow(1, 2, true) != mpf::Status::ok ||
        fabric.send(0, 1, 1, 42) != mpf::Status::ok) return 1;
    const auto work = fabric.receive(1);
    if (!work) return 1;
    const auto frame = mpf::encode({1, 2, work->tag, work->payload + 1});
    if (!frame) return 1;
    const auto decoded = mpf::decode(*frame);
    if (!decoded || decoded->source != 1 ||
        fabric.send(1, decoded->destination, decoded->tag, decoded->payload) != mpf::Status::ok) return 1;
    const auto result = fabric.receive(2);
    if (!result || result->payload != 43) return 1;
    std::cout << "MPF reference model: three logical endpoints, result=" << result->payload << '\n';
    return 0;
}
