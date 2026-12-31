#include <kamek.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartValues.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Modes.hpp>

//Blooper: the ink stays as in the game, and as long as it is on a kart some of its stats are lower.
//Each hit takes a few stats at random, each by its own amount. They are picked from the seed of the race,
//so online every console picks the same ones

namespace Unhinged {
namespace Items {

enum SquidStat {
    SQUID_SPEED,
    SQUID_ACCELERATION,
    SQUID_HANDLING,
    SQUID_DRIFT,
    SQUID_OFFROAD,
    SQUID_MINITURBO,
    SQUID_STAT_COUNT
};

static const int MIN_HIT_STATS = 2; //how many stats a hit lowers
static const int MAX_HIT_STATS = 4;
static const int MIN_LOSS = 5; //percent
static const int MAX_LOSS = 10;
static const int FIRST_OFFROAD = 2; //KCL types of weak, normal and heavy off road
static const int OFFROAD_TYPES = 3;
static const int MAX_KARTS = 24;

//The stats of each kart without ink
struct CleanStats {
    float baseSpeed;
    float standardAcceleration[4];
    float driftAcceleration[2];
    float manualHandling;
    float autoHandling;
    float handlingReactivity;
    float manualDrift;
    float automaticDrift;
    float offroad[OFFROAD_TYPES];
    u32 mt;
};
static CleanStats clean[MAX_KARTS];
static bool isSaved;
static bool isLowered[MAX_KARTS];
static u8 hits[MAX_KARTS];

static void ResetSquid() {
    isSaved = false;
    for(int i = 0; i < MAX_KARTS; ++i) {
        isLowered[i] = false;
        hits[i] = 0;
    }
}
static RaceLoadHook squidLoad(ResetSquid);

static void Save(CleanStats& save, const Kart::Movement& movement, const Kart::Stats& stats) {
    save.baseSpeed = movement.baseSpeed;
    for(int i = 0; i < 4; ++i) save.standardAcceleration[i] = stats.standard_acceleration_as[i];
    for(int i = 0; i < 2; ++i) save.driftAcceleration[i] = stats.drift_acceleration_as[i];
    save.manualHandling = stats.manualHandling;
    save.autoHandling = stats.autoHandling;
    save.handlingReactivity = stats.handlingReactivity;
    save.manualDrift = stats.manualDrift;
    save.automaticDrift = stats.automaticDrift;
    for(int i = 0; i < OFFROAD_TYPES; ++i) save.offroad[i] = stats.speedFactors[FIRST_OFFROAD + i];
    save.mt = stats.mt;
}

//Writes the clean stats scaled by factor; with all factors at 1 the kart is back to normal
static void Write(const CleanStats& save, const float* factor, Kart::Movement& movement, Kart::Stats& stats) {
    movement.baseSpeed = save.baseSpeed * factor[SQUID_SPEED];
    for(int i = 0; i < 4; ++i) {
        stats.standard_acceleration_as[i] = save.standardAcceleration[i] * factor[SQUID_ACCELERATION];
    }
    for(int i = 0; i < 2; ++i) {
        stats.drift_acceleration_as[i] = save.driftAcceleration[i] * factor[SQUID_ACCELERATION];
    }
    stats.manualHandling = save.manualHandling * factor[SQUID_HANDLING];
    stats.autoHandling = save.autoHandling * factor[SQUID_HANDLING];
    stats.handlingReactivity = save.handlingReactivity * factor[SQUID_HANDLING];
    stats.manualDrift = save.manualDrift * factor[SQUID_DRIFT];
    stats.automaticDrift = save.automaticDrift * factor[SQUID_DRIFT];
    for(int i = 0; i < OFFROAD_TYPES; ++i) {
        stats.speedFactors[FIRST_OFFROAD + i] = save.offroad[i] * factor[SQUID_OFFROAD];
    }
    stats.mt = static_cast<u32>(save.mt * factor[SQUID_MINITURBO] + 0.5f);
}

//Which stats this hit lowers, and by how much
static void PickLosses(float* factor, int player, int hit) {
    u32 random = Hash(GetRaceSeed() ^ Hash((player << 16) | hit));
    int order[SQUID_STAT_COUNT];
    for(int i = 0; i < SQUID_STAT_COUNT; ++i) order[i] = i;

    const int count = MIN_HIT_STATS + random % (MAX_HIT_STATS - MIN_HIT_STATS + 1);
    for(int i = 0; i < count; ++i) {
        random = Hash(random + 1);
        const int j = i + random % (SQUID_STAT_COUNT - i);
        const int stat = order[j];
        order[j] = order[i];
        random = Hash(random + 1);
        const int loss = MIN_LOSS + random % (MAX_LOSS - MIN_LOSS + 1);
        factor[stat] = 1.0f - loss / 100.0f;
    }
}

static void SquidFrame() {
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return;
    if(Raceinfo::sInstance->stage != RACESTAGE_RACE) return;
    const Kart::Manager* manager = Kart::Manager::sInstance;
    const int count = manager->playerCount < MAX_KARTS ? manager->playerCount : MAX_KARTS;

    //All read before any is changed, in case two karts share their stats
    if(!isSaved) {
        for(int i = 0; i < count; ++i) {
            const Kart::Pointers& pointers = manager->players[i]->pointers;
            Save(clean[i], *pointers.kartMovement, *pointers.values->statsAndBsp.stats);
        }
        isSaved = true;
    }

    for(int i = 0; i < count; ++i) {
        const Kart::Pointers& pointers = manager->players[i]->pointers;
        const bool inked = pointers.kartMovement->blooperCharacterInk > 0;
        if(inked == isLowered[i]) continue;
        isLowered[i] = inked;

        float factor[SQUID_STAT_COUNT];
        for(int j = 0; j < SQUID_STAT_COUNT; ++j) factor[j] = 1.0f;
        if(inked) PickLosses(factor, i, hits[i]++);
        Write(clean[i], factor, *pointers.kartMovement, *pointers.values->statsAndBsp.stats);
    }
}
static RaceFrameHook squidFrame(SquidFrame);

}//namespace Items
}//namespace Unhinged
