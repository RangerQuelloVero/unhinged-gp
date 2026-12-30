#include <kamek.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Modes.hpp>

//Ice event: the karts keep sliding the way they were going when they turn.
//Each frame the game moves the direction of travel of a kart towards where it points, by kclRotFactor (1 on a
//normal road, set again from the ground under the wheels): a small part of it makes the road slippery

namespace Unhinged {
namespace Events {

static const float ICE_GRIP = 0.08f; //part of the normal grip left, lower slides more
static const float ICE_DRIFT_GRIP = 0.3f; //same while drifting: with less the kart goes sideways and misses turns
static const u32 DRIFTING = 0x8 | 0x10000000; //bits of Kart::Status::bitfield0, manual and automatic drift
static const int MAX_KARTS = 24;

class IceEvent : public Event {
public:
    IceEvent() : Event(EXTREME) {}
    const char* GetName() const override { return "Ghiaccio"; }
    const char* GetIconPane() const override { return "ice"; }
};
static IceEvent iceEvent;

//What was written the last time: the game does not set the value again for karts in the air,
//which must not lose grip a second time
static float written[MAX_KARTS];

static void ResetIce() {
    for(int i = 0; i < MAX_KARTS; ++i) written[i] = -1.0f;
}
static RaceLoadHook iceLoad(ResetIce);

static void FreezeRoad() {
    const float strength = iceEvent.GetStrength();
    if(strength <= 0.0f || Raceinfo::sInstance->stage != RACESTAGE_RACE) return;
    const Kart::Manager* manager = Kart::Manager::sInstance;
    for(int i = 0; i < manager->playerCount && i < MAX_KARTS; ++i) {
        const Kart::Pointers& pointers = manager->players[i]->pointers;
        Kart::Movement* movement = pointers.kartMovement;
        if(movement->kclRotFactor == written[i]) continue;
        const float left = (pointers.kartStatus->bitfield0 & DRIFTING) != 0 ? ICE_DRIFT_GRIP : ICE_GRIP;
        movement->kclRotFactor *= 1.0f - strength * (1.0f - left);
        written[i] = movement->kclRotFactor;
    }
}
static RaceFrameHook iceFrame(FreezeRoad);

}//namespace Events
}//namespace Unhinged
