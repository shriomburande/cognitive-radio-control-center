#include "../Desktop/validationmetrics.h"
#include <cassert>
#include <cmath>
#include <iostream>
using namespace ValidationMetrics;
int main() {
    assert(packetDelta(0,0,1,1)==Delta::Success);
    assert(packetDelta(9,8,10,8)==Delta::Loss);
    assert(packetDelta(9,8,9,8)==Delta::None);
    assert(packetDelta(9,8,9,9)==Delta::Gap);
    assert(packetDelta(9,8,11,9)==Delta::Gap);
    assert(packetDelta(9,8,0,0)==Delta::Gap);
    assert(packetDelta(0,0,1,2)==Delta::Gap);
    assert(packetDelta(9,10,10,10)==Delta::Gap);
    assert(pdr(0,0)<0 && pdr(3,4)<0);
    assert(pdr(10,0)==0 && pdr(10,10)==100);
    assert(std::abs(pdr(3,2)-66.6666667)<0.001);
    std::uint64_t sent=0,received=0,outcomes=0,delivered=0;
    for (int i=0; i<100; ++i) {
        auto oldS=sent,oldR=received;
        ++sent; if (i%4) ++received;
        auto d=packetDelta(oldS,oldR,sent,received);
        if (d==Delta::Success || d==Delta::Loss) ++outcomes;
        if (d==Delta::Success) ++delivered;
    }
    assert(outcomes==100 && delivered==75 && pdr(outcomes,delivered)==75.0);
    std::cout << "PASS: counter deltas, no duplicate samples, resets, inconsistent counters, 75/100 delivery and absent metrics\n";
}
