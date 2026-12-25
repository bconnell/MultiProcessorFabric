#include "mpf/fabric.hpp"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <random>
#include <string_view>

namespace {
using mpf::Fabric;
using mpf::EndpointId;
using mpf::Status;
using mpf::Message;
void require(bool value, const char* reason) {
    if (!value) { std::cerr << reason << '\n'; std::exit(EXIT_FAILURE); }
}
void contract() {
    Fabric bad(0, 0);
    require(!bad.valid() && bad.send(0,1,0,0)==Status::invalid_configuration,"bad configuration");
    require(!Fabric(17,1).valid() && !Fabric(2,33).valid(),"bounds");
    Fabric f(4,2);
    require(f.send(0,1,1,0)==Status::offline,"offline");
    for (EndpointId id=0; id<4; ++id) require(f.set_online(id,true)==Status::ok,"online");
    require(f.send(0,1,1,0)==Status::denied,"default deny");
    require(f.send(0,0,1,0)==Status::invalid_endpoint,"self");
    require(f.set_online(255,true)==Status::invalid_endpoint,"invalid endpoint");
    require(f.allow(0,1,true)==Status::ok && f.allow(2,1,true)==Status::ok,"grant");
    require(f.send(0,1,1,10)==Status::ok && f.send(2,1,2,20)==Status::ok,"enqueue");
    require(f.send(0,1,3,30)==Status::full && f.pending(1)==2,"backpressure");
    require(f.receive(1)==Message{0,1,1,10},"fifo first");
    require(f.send(0,1,3,30)==Status::ok,"wraparound");
    require(f.allow(0,1,false)==Status::ok,"revoke");
    require(f.receive(1)==Message{2,1,2,20} && !f.receive(1),"revoke preserves unrelated message");
    require(f.allow(0,1,true)==Status::ok && f.allow(1,0,true)==Status::ok,"grant again");
    require(f.send(0,1,4,40)==Status::ok && f.send(1,0,5,50)==Status::ok && f.send(2,1,6,60)==Status::ok,"incident traffic");
    require(f.set_online(0,false)==Status::ok && f.pending(0)==0 && f.pending(1)==1,"reset purge");
    require(f.set_online(0,true)==Status::ok && f.send(0,1,4,40)==Status::denied && f.send(1,0,5,50)==Status::denied,"reset revokes both directions");
    require(f.receive(1)==Message{2,1,6,60},"reset preserves unrelated traffic");
    require(!f.receive(255) && f.pending(255)==0,"invalid read");
    Fabric maximum(16,32);
    require(maximum.valid(),"maximum configuration");
    require(maximum.set_online(0,true)==Status::ok && maximum.set_online(15,true)==Status::ok && maximum.allow(0,15,true)==Status::ok,"max endpoints");
    for (std::uint64_t i=0;i<32;++i) require(maximum.send(0,15,i,i)==Status::ok,"max depth");
    require(maximum.send(0,15,32,32)==Status::full,"max overflow");
    for (std::uint64_t i=0;i<32;++i) require(maximum.receive(15)==Message{0,15,i,i},"max fifo");
    std::cout << "contract cases passed\n";
}
// Separate deque-based behavioral oracle, with no reuse of ring-buffer or purge implementation.
void oracle() {
    constexpr std::size_t n=4;
    constexpr std::size_t capacity=3;
    Fabric f(n,capacity);
    std::array<bool,n> online{};
    std::array<std::array<bool,n>,n> allowed{};
    std::array<std::deque<Message>,n> queues{};
    std::mt19937 rng(0x4d5046U);
    for (std::uint64_t step=0;step<100000;++step) {
        const auto a=static_cast<EndpointId>(rng()%6U), b=static_cast<EndpointId>(rng()%6U);
        const auto op=rng()%5U;
        const bool flag=(rng()%2U)!=0;
        const bool pair_valid=a<n && b<n && a!=b;
        if (op==0) {
            auto expected=Status::invalid_endpoint;
            if(a<n) {
                expected=Status::ok; online[a]=flag;
                if(!flag) {
                    for(std::size_t i=0;i<n;++i) { allowed[a][i]=false; allowed[i][a]=false; }
                    for(auto& q:queues) std::erase_if(q,[a](const Message& m){return m.source==a || m.destination==a;});
                }
            }
            require(f.set_online(a,flag)==expected,"oracle online");
        } else if(op==1) {
            auto expected=Status::invalid_endpoint;
            if(pair_valid) {
                if(flag && (!online[a] || !online[b])) expected=Status::offline;
                else { expected=Status::ok; allowed[a][b]=flag;
                    if(!flag) std::erase_if(queues[b],[a](const Message& m){return m.source==a;}); }
            }
            require(f.allow(a,b,flag)==expected,"oracle permission");
        } else if(op==2 || op==3) {
            auto expected=Status::invalid_endpoint;
            if(pair_valid) {
                if(!online[a] || !online[b]) expected=Status::offline;
                else if(!allowed[a][b]) expected=Status::denied;
                else if(queues[b].size()==capacity) expected=Status::full;
                else {expected=Status::ok; queues[b].push_back({a,b,step,~step});}
            }
            require(f.send(a,b,step,~step)==expected,"oracle send");
        } else {
            std::optional<Message> expected;
            if(a<n && online[a] && !queues[a].empty()) {expected=queues[a].front();queues[a].pop_front();}
            require(f.receive(a)==expected,"oracle receive");
        }
        for(EndpointId i=0;i<n;++i) require(f.pending(i)==queues[i].size(),"oracle queue length");
    }
    for(EndpointId i=0;i<n;++i) {
        for(const auto& msg:queues[i]) require(f.receive(i)==msg,"oracle final drain");
        require(!f.receive(i),"oracle final empty");
    }
    std::cout << "100000 deterministic oracle operations passed\n";
}
} // namespace
int main(int argc,char** argv) {
    if(argc!=2) return EXIT_FAILURE;
    const std::string_view mode(argv[1]);
    if(mode=="contract") contract();
    else if(mode=="oracle") oracle();
    else return EXIT_FAILURE;
    return EXIT_SUCCESS;
}
