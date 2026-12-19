#ifndef CR9_RADIOFRAME_H
#define CR9_RADIOFRAME_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>

namespace CR9 {
constexpr size_t MaxMessage = 200;
constexpr size_t HeaderSize = 10;
constexpr size_t MaxFrame = HeaderSize + MaxMessage;
enum Type : uint8_t { Probe = 1, ProbeAck = 2, Message = 3, MessageAck = 4 };
struct Frame {
    uint8_t type = 0;
    uint32_t id = 0;
    uint8_t length = 0;
    uint8_t payload[MaxMessage] = {};
};
inline bool valid(uint8_t type, uint32_t id, size_t n) {
    return id != 0 && ((type == Message && n > 0 && n <= MaxMessage) ||
           ((type == Probe || type == ProbeAck || type == MessageAck) && n == 0));
}
inline size_t encode(uint8_t type, uint32_t id, const uint8_t *payload, size_t n,
                     uint8_t *out, size_t capacity) {
    if (!valid(type, id, n) || !out || capacity < HeaderSize + n || (n && !payload)) return 0;
    memcpy(out, "CR9!", 4);
    out[4] = type;
    for (unsigned i = 0; i < 4; ++i) out[5+i] = uint8_t(id >> (8*i));
    out[9] = uint8_t(n);
    if (n) memcpy(out + HeaderSize, payload, n);
    return HeaderSize + n;
}
inline bool decode(const uint8_t *data, size_t n, Frame &out) {
    if (!data || n < HeaderSize || n > MaxFrame || memcmp(data, "CR9!", 4) != 0) return false;
    uint32_t id = 0;
    for (unsigned i = 0; i < 4; ++i) id |= uint32_t(data[5+i]) << (8*i);
    const size_t len = data[9];
    if (n != HeaderSize + len || !valid(data[4], id, len)) return false;
    out.type = data[4]; out.id = id; out.length = uint8_t(len);
    if (len) memcpy(out.payload, data + HeaderSize, len);
    return true;
}
inline int digit(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}
inline bool fromHex(const char *s, size_t n, uint8_t *out, size_t capacity, size_t &written) {
    written = 0;
    if (!s || !out || !n || n % 2 || n / 2 > capacity) return false;
    for (size_t i = 0; i < n; i += 2) {
        const int a = digit(s[i]), b = digit(s[i+1]);
        if (a < 0 || b < 0) return false;
        out[i/2] = uint8_t((a << 4) | b);
    }
    written = n / 2; return true;
}
inline bool unicastMac(const uint8_t *mac) {
    if (!mac || (mac[0] & 1)) return false;
    uint8_t bits = 0;
    for (int i=0; i<6; ++i) bits |= mac[i];
    return bits != 0;
}
}
#endif
