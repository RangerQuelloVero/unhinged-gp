#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <Unhinged/Race/FinishCountdown.hpp>

//Online the game closes a race after 5 minutes, or as soon as a single kart is still racing: 20 laps need more.
//Here the race has no length limit, and the others have 5 minutes once the first one finishes

namespace Unhinged {

static const u32 COUNTDOWN = 5 * 60 * 1000; //ms
static const u32 NO_LIMIT = 99 * 60 * 1000; //the race timer does not go further
static const u32 FINISHED = 0x2; //RaceinfoPlayer::stateFlags

//1 racer left is enough to keep the race open, the game asks for 2
kmWrite32(0x8053fb00, 0x2c060000); //cmpwi r6, 1 -> cmpwi r6, 0

//Online the game also drops everyone after 6 minutes (the "5:56 disconnection"): never set that flag
//Same patch as CLF78's Hide and Seek (code by Ro), ble -> b
kmWrite32(0x8053F478, 0x4800000C);

static u32 ToMs(const Timer& timer) { return (timer.minutes * 60 + timer.seconds) * 1000 + timer.milliseconds; }

u32 GetOnlineRaceEnd() {
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    u32 end = NO_LIMIT;
    for(u32 i = 0; i < playerCount; ++i) {
        const RaceinfoPlayer* player = raceinfo->players[i];
        if((player->stateFlags & FINISHED) == 0 || player->raceFinishTime == nullptr) continue;
        const u32 finish = ToMs(*player->raceFinishTime) + COUNTDOWN;
        if(finish < end) end = finish;
    }
    return end;
}

}//namespace Unhinged
