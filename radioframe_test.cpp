#include "../Firmware/CognitiveRadioESP32/radioframe.h"
#include <cassert>
#include <iostream>
using namespace CR9;
int main() {
    uint8_t raw[MaxFrame], msg[MaxMessage];
    for (size_t i=0; i<MaxMessage; ++i) msg[i]=uint8_t(i);
    Frame f;
    auto n=encode(Message,0xfedcba98,msg,MaxMessage,raw,sizeof(raw));
    assert(n==210 && decode(raw,n,f) && f.id==0xfedcba98 && f.length==200);
    assert(memcmp(f.payload,msg,200)==0);
    assert(!decode(raw,n-1,f));
    assert(!decode(raw,n+1,f));
    raw[0]='X'; assert(!decode(raw,n,f));
    assert(!encode(Message,0,msg,200,raw,sizeof(raw)));
    assert(!encode(Message,1,msg,201,raw,sizeof(raw)));
    assert(!encode(Probe,1,msg,1,raw,sizeof(raw)));
    assert(!encode(ProbeAck,1,nullptr,0,raw,9));
    for (auto t:{Probe,ProbeAck,MessageAck}) {
        n=encode(t,123,nullptr,0,raw,sizeof(raw));
        assert(n==10 && decode(raw,n,f) && f.type==t && f.id==123);
    }
    assert(!encode(99,1,nullptr,0,raw,sizeof(raw)));
    size_t len;
    assert(fromHex("412c0aff",8,msg,sizeof(msg),len) && len==4 &&
           msg[0]=='A' && msg[1]==',' && msg[2]=='\n' && msg[3]==255);
    assert(!fromHex("0z",2,msg,sizeof(msg),len));
    assert(!fromHex("abc",3,msg,sizeof(msg),len));
    assert(!fromHex("abcd",4,msg,1,len));
    assert(fromHex("020000000001",12,msg,sizeof(msg),len) && len==6 && unicastMac(msg));
    assert(fromHex("FFFFFFFFFFFF",12,msg,sizeof(msg),len) && !unicastMac(msg));
    assert(fromHex("000000000000",12,msg,sizeof(msg),len) && !unicastMac(msg));
    std::cout<<"PASS: radio frame round-trip, max length, ACK types, malformed packet rejection, hex and MAC checks\n";
}
