#include <kamek.hpp>
#include <MarioKartWii/Kart/KartPointers.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPhysics.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Events/TornadoEvent.hpp>
#include <Unhinged/Modes.hpp>

//Tornado: the sky turns grey (FogEvent.cpp), a giant funnel spins on the horizon (TornadoDraw.cpp), a wind drags
//the karts like the water of Koopa Cape, and now and then a gust throws them. Everyone gets the same wind, in the
//same direction, but it arrives first to who is ahead: a kart feels it later the farther behind it is.
//Light characters suffer it more than heavy ones. All from the race seed, timer and positions.

namespace Unhinged {
namespace Events {

static const u32 GUST_SLOT = 300; //frames: one change of wind in each, at a random moment of it,
static const u32 GUST_JITTER = 200; //so a gust lasts from 100 to 500 frames
static const float WEAKEST = 10.0f; //speed added to the kart's, which at full speed does about 90 units a frame:
static const float STRONGEST = 36.0f; //with the wind behind it goes faster, against it slower
static const float CHANGE = 0.6f; //how fast the wind on a kart turns into the new one, per frame
static const float IN_THE_AIR = 0.5f; //part of the wind left while off the ground

static const float LAG_PER_LAP = 3600.0f; //frames the wind takes to travel back one lap from the 1st
static const float MAX_LAG = 240.0f;

static const u32 HIT_SLOT = 360; //frames: one hit in each,
static const u32 HIT_JITTER = 240; //at a random moment of it
static const u32 HIT_LATE = 30; //a kart whose delay jumps past the moment is still hit within these
static const float SOFTEST_HIT = 28.0f; //speed thrown along the wind
static const float HARDEST_HIT = 52.0f;
static const float LOWEST_HIT = 18.0f; //and upwards, so that the ground does not stop the kart at once
static const float HIGHEST_HIT = 30.0f;

//For light, medium and heavy vehicles
static const float WEIGHT_FACTOR[3] = { 1.35f, 1.0f, 0.7f };
static const int MAX_KARTS = 12;

static const u32 OUT_OF_BOUNDS = 0x10; //Kart::Status::bitfield0
static const u32 GROUND = 0x40000;
static const u32 IN_CANNON = 0x10; //bitfield1
static const u32 IN_STAR = 0x80000000;
static const u32 IN_MEGA = 0x8000; //bitfield2
static const u32 IN_BULLET = 0x8000000;
static const u32 REMOTE = 0x8; //bitfield4: moved by its own console

class TornadoEvent : public Event {
public:
    TornadoEvent() : Event(EXTREME) {}
    const char* GetName() const override { return "Tornado"; }
    const char* GetIconPane() const override { return "tornado"; }
};
static TornadoEvent tornado;

float GetTornadoStrength() { return tornado.GetStrength(); }

//Eight directions on the ground
static const float DIRECTIONS[8][2] = {
    { 1.0f, 0.0f }, { 0.707f, 0.707f }, { 0.0f, 1.0f }, { -0.707f, 0.707f },
    { -1.0f, 0.0f }, { -0.707f, -0.707f }, { 0.0f, -1.0f }, { 0.707f, -0.707f }
};

static float Fraction(u32 value) { return static_cast<float>(value >> 16) / 65536.0f; } //0 to 1

//What is on each kart
struct KartWind {
    float x, z;
    u32 hitSlot; //the last one that hit it
};
static KartWind karts[MAX_KARTS];

static void ResetWind() {
    for(int i = 0; i < MAX_KARTS; ++i) {
        karts[i].x = 0.0f;
        karts[i].z = 0.0f;
        karts[i].hitSlot = 0xFFFFFFFF;
    }
}
static RaceLoadHook windLoad(ResetWind);

//The wind which blows at that moment, the same for everyone: its direction, of length 1, and its speed
static const float* GetWind(u32 frame, float& speed) {
    const u32 seed = GetRaceSeed();
    u32 gust = frame / GUST_SLOT;
    if(gust > 0 && frame < gust * GUST_SLOT + Hash(seed + gust) % GUST_JITTER) --gust;
    const u32 random = Hash(seed ^ Hash(gust + 0x70A4));
    speed = WEAKEST + (STRONGEST - WEAKEST) * Fraction(random);
    return DIRECTIONS[random & 7];
}

//The moment of the wind a kart is in: behind the 1st, it still has what the 1st had a little before
static u32 LocalFrame(const Raceinfo& raceinfo, int player) {
    const float gap = raceinfo.players[raceinfo.playerIdInEachPosition[0]]->raceCompletion
        - raceinfo.players[player]->raceCompletion;
    float lag = gap * LAG_PER_LAP;
    if(lag < 0.0f) lag = 0.0f;
    if(lag > MAX_LAG) lag = MAX_LAG;
    const u32 late = static_cast<u32>(lag);
    return raceinfo.raceFrames > late ? raceinfo.raceFrames - late : 0;
}

static float Approach(float value, float target) {
    if(value + CHANGE < target) return value + CHANGE;
    if(value - CHANGE > target) return value - CHANGE;
    return target;
}

//The hit of this moment, if there is one
static void Hit(u32 frame, int player, const Kart::Status& status, float weight, Kart::Physics& physics) {
    const u32 slot = frame / HIT_SLOT;
    const u32 random = Hash(GetRaceSeed() ^ Hash(slot + 0x4177));
    const u32 moment = slot * HIT_SLOT + random % HIT_JITTER;
    if(karts[player].hitSlot == slot || frame < moment || frame - moment >= HIT_LATE) return;
    karts[player].hitSlot = slot;

    if((status.bitfield0 & GROUND) == 0) return;
    if((status.bitfield1 & IN_STAR) != 0 || (status.bitfield2 & IN_MEGA) != 0) return; //too heavy to be thrown

    //The way the wind blows at that moment, for everyone
    float wind;
    const float* direction = GetWind(moment, wind);
    const float force = (SOFTEST_HIT + (HARDEST_HIT - SOFTEST_HIT) * Fraction(Hash(random + 1))) * weight;
    physics.speed0.x += direction[0] * force;
    physics.speed0.y += (LOWEST_HIT + (HIGHEST_HIT - LOWEST_HIT) * Fraction(Hash(random + 2))) * weight;
    physics.speed0.z += direction[1] * force;
}

//In place of the game's call of the physics update of each kart. The wind is one more speed, as the water's:
//added only for this update, so that what the game keeps of it stays untouched
static void UpdateWithWind(Kart::Physics* physics, bool unknown, float one, float maxSpeed) {
    float x = 0.0f, z = 0.0f;
    const float strength = tornado.GetStrength();
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(strength > 0.0f && raceinfo->stage == RACESTAGE_RACE) {
        const Kart::Manager* manager = Kart::Manager::sInstance;
        for(int i = 0; i < manager->playerCount && i < MAX_KARTS; ++i) {
            const Kart::Pointers& pointers = manager->players[i]->pointers;
            if(pointers.kartBody->kartPhysicsHolder->physics != physics) continue;

            const Kart::Status& status = *pointers.kartStatus;
            if((status.bitfield4 & REMOTE) != 0 || (status.bitfield0 & OUT_OF_BOUNDS) != 0) break;
            if((status.bitfield1 & IN_CANNON) != 0 || (status.bitfield2 & IN_BULLET) != 0) break;

            //Vehicles are listed small, medium and large in turn
            const float weight = WEIGHT_FACTOR[Racedata::sInstance->racesScenario.players[i].kartId % 3];
            const u32 frame = LocalFrame(*raceinfo, i);
            float wind;
            const float* direction = GetWind(frame, wind);
            karts[i].x = Approach(karts[i].x, direction[0] * wind);
            karts[i].z = Approach(karts[i].z, direction[1] * wind);

            float scale = strength * weight;
            if((status.bitfield0 & GROUND) == 0) scale *= IN_THE_AIR;
            x = karts[i].x * scale;
            z = karts[i].z * scale;
            if(strength >= 1.0f) Hit(frame, i, status, weight, *physics);
            break;
        }
    }
    physics->speed2.x += x;
    physics->speed2.z += z;
    physics->Update(unknown, one, maxSpeed);
    physics->speed2.x -= x;
    physics->speed2.z -= z;
}
kmCall(0x8059FB5C, UpdateWithWind);

}//namespace Events
}//namespace Unhinged
