#ifndef _UNHINGED_MODES_
#define _UNHINGED_MODES_
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/RKNet/RKNetController.hpp>
#include <MarioKartWii/RKNet/RH1.hpp>

//Which races Unhinged GP changes

namespace Unhinged {

inline bool IsOnlineRace(GameMode mode) { return mode == MODE_PRIVATE_VS || mode == MODE_PUBLIC_VS; }

//Time trials, battles and ghosts stay as they are
inline bool IsUnhingedRace(GameMode mode) { return mode == MODE_GRAND_PRIX || mode == MODE_VS_RACE || IsOnlineRace(mode); }

//The same on every console of a race. Online each console has its own randomSeed: the id of the track vote,
//which the host picks and the others receive, is used instead (as Extensions/LECODE/XPF.cpp does)
inline u32 GetRaceSeed() {
    const RacedataSettings& settings = Racedata::sInstance->racesScenario.settings;
    if(!IsOnlineRace(settings.gamemode)) return settings.randomSeed;
    const RKNet::Controller* controller = RKNet::Controller::sInstance;
    const RKNet::ControllerSub& sub = controller->subs[controller->currentSub];
    if(sub.localAid == sub.hostAid) return settings.selectId;
    return controller->GetReceivedPacketHolder<RKNet::RACEHEADER1Packet>(sub.hostAid)->packet->selectId;
}

//Scrambles a number: the same seed and time give the same result on every console
inline u32 Hash(u32 value) {
    value = (value ^ (value >> 16)) * 0x45d9f3b;
    value = (value ^ (value >> 16)) * 0x45d9f3b;
    return value ^ (value >> 16);
}

}//namespace Unhinged
#endif
