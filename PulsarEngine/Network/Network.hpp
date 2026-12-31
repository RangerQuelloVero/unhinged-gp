#ifndef _PUL_NETWORK_
#define _PUL_NETWORK_

#include <Config.hpp>

namespace Pulsar {
namespace Network {

enum DenyType {
    DENY_TYPE_NORMAL,
    DENY_TYPE_BAD_PACK,
    DENY_TYPE_OTT,
};

class Mgr { //Manages network related stuff within Pulsar
public:
    Mgr() : hostItemRules(0), hostEventRules(0), racesPerGP(3), curBlockingArrayIdx(0) {}
    u32 hostContext;
    u32 hostItemRules; //Unhinged: Unhinged/Rules.hpp
    u32 hostEventRules;
    DenyType denyType;
    u8 deniesCount;
    u8 ownStatusData;
    u8 statusDatas[30];
    u8 curBlockingArrayIdx;
    u8 racesPerGP;
    u8 padding[2];
    PulsarId* lastTracks;
};

}//namespace Network
}//namespace Pulsar

#endif