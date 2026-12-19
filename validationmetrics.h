#ifndef VALIDATIONMETRICS_H
#define VALIDATIONMETRICS_H
#include <cstdint>

namespace ValidationMetrics {
enum class Delta { None, Success, Loss, Gap };
inline Delta packetDelta(std::uint64_t oldSent, std::uint64_t oldReceived,
                         std::uint64_t sent, std::uint64_t received) {
    // Reject reset, skipped updates and inconsistent counters rather than guess.
    if (oldReceived > oldSent || received > sent || sent < oldSent || received < oldReceived)
        return Delta::Gap;
    const auto ds = sent - oldSent;
    const auto dr = received - oldReceived;
    if (ds == 0 && dr == 0) return Delta::None;
    if (ds != 1 || dr > 1) return Delta::Gap;
    return dr == 1 ? Delta::Success : Delta::Loss;
}
inline double pdr(std::uint64_t sent, std::uint64_t received) {
    if (!sent || received > sent) return -1.0;
    return 100.0 * (double(received) / double(sent));
}
}
#endif
