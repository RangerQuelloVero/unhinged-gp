#include <kamek.hpp>
#include <MarioKartWii/Archive/ArchiveMgr.hpp>
#include <MarioKartWii/Effect/EffectMgr.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Events/CometRainEvent.hpp>
#include <Unhinged/Modes.hpp>
#include <Unhinged/Dev/DevMode.hpp>

//Comet rain: the sky turns red and comets crash on the road, leaving fire for a few seconds.
//The comets are Grumble Volcano's fireballs, added to every track by tools/add_comets.py, which also lists
//points of the road in comets.bin. Each throw moves the whole flight of the ball to a random one of them:
//random, but only from the race seed and timer, so it can be the same on every console.

extern "C" void VolcanoBallSpawnerUpdate(void* spawner); //the game's, the name is in GameSource/symbols.txt

namespace Unhinged {
namespace Events {

static const u32 LAUNCH_EVERY = 20; //frames between two comets
static const u32 STEP = 7; //order of the comets, coprime with their number so that all of them fly
static const u16 COMET_MAGIC = 0xC0ED; //setting 4 of the comets added to the tracks
static const u32 COMETS = 16; //per track
static const u32 BALLS = 2; //which each comet can have in the air
static const u32 ROAD_POINTS = 128; //their number has to be a power of 2
static const float SIDE = 30.0f; //how far from the middle of the road, for each unit of its width

//comets.bin of the track
struct RoadPoint { float x, y, z, width; };
struct CometFile {
    float homes[COMETS][3]; //where the flight of each comet ends as it is in the course file
    RoadPoint road[ROAD_POINTS]; //evenly spaced along a lap
};
static const CometFile* cometFile;

//Start of the game's fireball, as much as is needed here
struct Ball {
    u8 unknown_0x0[0x30];
    float position[3]; //0x30
    u8 unknown_0x3c[0x7c];
    u32 state; //0xb8, 0 waiting, 1 flying, 2 burning
};

struct Move {
    const Ball* ball;
    float offset[3];
    bool applied; //the ball's position already includes it
};
static Move moves[COMETS * BALLS];

class CometRainEvent : public Event {
public:
    CometRainEvent() : Event(EXTREME, SMALL) {}
    const char* GetName() const override { return "Comete"; }
    const char* GetIconPane() const override { return "comet"; }
protected:
    //Asked before the race has loaded: the file is checked, not what was read from it
    bool IsEnabled() const override {
        return ArchiveMgr::sInstance->GetFile(ARCHIVE_HOLDER_COURSE, "comets.bin") != nullptr;
    }
};
static CometRainEvent cometRain;

float GetRedSkyStrength() { return cometRain.GetStrength(); }

//Maple Treeway's leaves rising from the ground, only decoration. The game has room for the effects of 8 kinds of
//objects per track and does not check: that track already has 8, so with the comets these leave their place to the fire
static const u16 RISING_LEAVES = 753; //EnvKarehaUp
static GOBJ* removedLeaves;
static u16 leavesPresence;

//Done before the game creates the objects of the track: without this event the comets are not created at all
void PrepareComets() {
    removedLeaves = nullptr;
    const KMP::GOBJSection* section = KMP::Manager::sInstance->gobjSection;
    if(section == nullptr || ArchiveMgr::sInstance->GetFile(ARCHIVE_HOLDER_COURSE, "comets.bin") == nullptr) return;
    const u16 presence = Mgr::IsInRace(cometRain) ? 63 : 0; //63 is what tools/add_comets.py writes
    for(int i = 0; i < section->pointCount; ++i) {
        GOBJ& object = *section->holdersArray[i]->raw;
        if(static_cast<u16>(object.settings[4]) == COMET_MAGIC) object.presenceFlags = presence;
        else if(object.objID == RISING_LEAVES && presence != 0 && removedLeaves == nullptr) { //there is only one
            removedLeaves = &object;
            leavesPresence = object.presenceFlags;
            object.presenceFlags = 0;
        }
    }
}

//The game loads the effects of every kind of object in the course file, even of those it has not created.
//The ones left out above are hidden from it: the fire without the comets, the rising leaves with them
static void LoadRaceEffects(Effects::Mgr& mgr) {
    static const u16 HIDDEN = 0xFFFF; //not 0, which the game gives to the names it does not know
    const KMP::GOBJSection* section = KMP::Manager::sInstance->gobjSection;
    const int count = section != nullptr ? section->pointCount : 0;
    u16 cometId = 0;
    for(int i = 0; i < count; ++i) {
        GOBJ& object = *section->holdersArray[i]->raw;
        if(static_cast<u16>(object.settings[4]) != COMET_MAGIC || object.presenceFlags != 0) continue;
        cometId = object.objID;
        object.objID = HIDDEN;
    }
    u16 leavesId = 0;
    if(removedLeaves != nullptr) {
        leavesId = removedLeaves->objID;
        removedLeaves->objID = HIDDEN;
    }

    mgr.LoadRaceEffects();

    //The course file as it was, a restart reads it again
    for(int i = 0; i < count; ++i) {
        GOBJ& object = *section->holdersArray[i]->raw;
        if(static_cast<u16>(object.settings[4]) == COMET_MAGIC && object.objID == HIDDEN) object.objID = cometId;
    }
    if(removedLeaves != nullptr) {
        removedLeaves->objID = leavesId;
        removedLeaves->presenceFlags = leavesPresence;
        removedLeaves = nullptr;
    }
}
kmCall(0x8055461c, LoadRaceEffects);

static float Fraction(u32 value) { return static_cast<float>(value >> 16) / 65536.0f; } //0 to 1

//Where comet number "launch" of the race falls. Each one lands about 0.62 laps after the previous one, the
//golden ratio: spread over the whole lap without ever repeating the same places
static void PickPlace(u32 launch, float* place) {
    const u32 seed = GetRaceSeed();
    const u32 along = Hash(seed) + launch * 0x9e3779b9;
    const u32 index = (along >> 25) % ROAD_POINTS;
    const RoadPoint& from = cometFile->road[index];
    const RoadPoint& to = cometFile->road[(index + 1) % ROAD_POINTS];
    float between = static_cast<float>((along >> 9) & 0xFFFF) / 65536.0f;
    const float x = to.x - from.x, y = to.y - from.y, z = to.z - from.z;
    if(x * x + y * y + z * z > 36000000.0f) between = 0.0f; //a jump or a cannon, not road in between

    const float side = SIDE * from.width;
    place[0] = from.x + x * between + side * (2.0f * Fraction(Hash(seed + launch)) - 1.0f);
    place[1] = from.y + y * between;
    place[2] = from.z + z * between + side * (2.0f * Fraction(Hash(seed - launch - 1)) - 1.0f);
}

static Move* FindMove(const Ball* ball) {
    for(u32 i = 0; i < COMETS * BALLS; ++i) if(moves[i].ball == ball) return &moves[i];
    return nullptr; //a fireball of the track itself
}

//The game computes the speed of the ball from its height, so before it does the height goes back to the original
static void LowerBall(Ball* ball) {
    Move* move = FindMove(ball);
    if(move != nullptr && move->applied) ball->position[1] -= move->offset[1];
}

//Then the ball is moved where this throw goes
static void MoveBall(Ball* ball) {
    Move* move = FindMove(ball);
    if(move == nullptr) return;
    if(ball->state != 2) { //the game has just written the position along the original flight
        ball->position[0] += move->offset[0];
        ball->position[2] += move->offset[2];
    }
    ball->position[1] += move->offset[1];
    move->applied = true;
}

//Around the game's update of a flying fireball, which gets the ball in r3 and keeps it in r30
asmFunc BeforeFlight() {
    ASM(
        nofralloc;
    stwu r1, -0x10(r1);
    mflr r0;
    stw r0, 0x14(r1);
    mr r30, r3;
    bl LowerBall;
    mr r3, r30;
    lwz r0, 0x14(r1);
    mtlr r0;
    addi r1, r1, 0x10;
    blr;
    )
}
kmCall(0x806e3058, BeforeFlight);

asmFunc AfterFlight() {
    ASM(
        nofralloc;
    stwu r1, -0x10(r1);
    mflr r0;
    stw r0, 0x14(r1);
    mr r3, r30;
    bl MoveBall;
    lwz r0, 0x14(r1);
    mtlr r0;
    addi r1, r1, 0x10;
    lbz r0, 0xf8(r30);
    blr;
    )
}
kmCall(0x806e31b0, AfterFlight);

//Layout of the game's object which throws the fireballs
struct Spawner {
    u8 unknown_0x0[0xa0];
    const u16* const* gobj; //0xa0, holder of the object in the course file
    u8 unknown_0xa4[0xc];
    Ball** balls; //0xb0
    u8 unknown_0xb4[0x8];
    u32 ballCount; //0xbc
    u8 unknown_0xc0[0x4];
    u32 nextBall; //0xc4
};

//Replaces the update of every fireball thrower, those of the track itself keep working as usual
static void UpdateSpawner(Spawner* spawner) {
    const u16* gobj = *spawner->gobj;
    const u16* settings = gobj + 0x2A / 2;
    if(settings[4] != COMET_MAGIC) {
        VolcanoBallSpawnerUpdate(spawner);
        return;
    }

    const Raceinfo* raceinfo = Raceinfo::sInstance;
    if(!cometRain.IsActive() || raceinfo->raceFrames % LAUNCH_EVERY != 0) return;
    const u32 index = settings[6];
    const u32 launch = raceinfo->raceFrames / LAUNCH_EVERY;
    if(launch * STEP % COMETS != index || index >= COMETS || spawner->nextBall >= BALLS) return;

    Ball* ball = spawner->balls[spawner->nextBall];
    Move& move = moves[index * BALLS + spawner->nextBall];
    float place[3];
    PickPlace(launch, place);
#ifdef UGP_ONLINE_TEST
    Dev::Log(Dev::LOG_COMET, launch, index, Vec3(place[0], place[1], place[2]));
#endif
    for(int i = 0; i < 3; ++i) move.offset[i] = place[i] - cometFile->homes[index][i];
    move.applied = false;
    move.ball = ball;

    ball->state = 1; //thrown
    spawner->nextBall = (spawner->nextBall + 1) % spawner->ballCount;
}
kmWritePointer(0x808C6D88, UpdateSpawner);

//Done while the race loads, when the files of the track are there
static void LoadComets() {
    cometFile = static_cast<const CometFile*>(ArchiveMgr::sInstance->GetFile(ARCHIVE_HOLDER_COURSE, "comets.bin"));
    for(u32 i = 0; i < COMETS * BALLS; ++i) moves[i].ball = nullptr;
}
static RaceLoadHook cometsLoad(LoadComets);

}//namespace Events
}//namespace Unhinged
