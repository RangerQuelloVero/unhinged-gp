#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <MarioKartWii/Scene/GameScene.hpp>
#include <Unhinged/Dev/DevMode.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <core/rvl/OS/OS.hpp>

namespace Unhinged {
namespace Dev {

State state = { "UGP-DEVMODE-v1", 0, PLANNED_EVENTS, REAL_GAP };

static void ShiftLap(RaceinfoPlayer& player, int laps, int lapCount) {
    int lap = player.currentLap + laps;
    if(lap < 1) lap = 1;
    if(lap > lapCount) lap = lapCount;
    const int moved = lap - player.currentLap;
    player.currentLap = static_cast<u16>(lap);
    player.maxLap = static_cast<u8>(player.maxLap + moved);
    const float completion = static_cast<float>(moved);
    player.raceCompletion += completion;
    player.raceCompletionMax += completion;
    player.nextCheckpointLapCompletion += completion;
    player.nextCheckpointLapCompletionMax += completion;
}

#ifdef UGP_ONLINE_TEST
#ifdef UGP_PC
static const u32 LOG_SIZE = 1; //a WiiCompiled build has little memory left for the mod, its log is the printed one
#else
static const u32 LOG_SIZE = 2048;
#endif
static const u32 SNAPSHOT_EVERY = 600; //frames between two pictures of the items on the track
struct LogEntry { u32 kind; u32 time; u32 id; float position[3]; };
struct LogBuffer { char magic[16]; u32 seed; u32 count; LogEntry entries[LOG_SIZE]; };
static LogBuffer logBuffer = { "UGP-TESTLOG-1" };

void Log(LogKind kind, u32 time, u32 id, const Vec3& position) {
    logBuffer.seed = GetRaceSeed();
    LogEntry& entry = logBuffer.entries[logBuffer.count++ % LOG_SIZE];
    entry.kind = kind;
    entry.time = time;
    entry.id = id;
    entry.position[0] = position.x;
    entry.position[1] = position.y;
    entry.position[2] = position.z;
    OS::Report("UGPLOG %u %u %u %u %d %d %d\n", logBuffer.seed, kind, time, id,
        static_cast<int>(position.x), static_cast<int>(position.y), static_cast<int>(position.z));
}

static void Snapshot(u32 frame) {
    for(int objId = 0; objId < 0xF; ++objId) {
        const Item::ObjHolder& holder = Item::Manager::sInstance->itemObjHolders[objId];
        for(u32 i = 0; i < holder.bodyCount && i < holder.capacity; ++i) Log(LOG_ITEM, frame, objId, holder.itemObj[i]->position);
    }
}
#endif

static void Run(u8 playerId) {
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    const int lapCount = scenario.settings.lapCount;
    if(state.command == CMD_SHIFT_LAP) ShiftLap(*raceinfo->players[playerId], state.arg, lapCount);
    else if(state.command == CMD_LAST_LAP) {
        const int laps = lapCount - raceinfo->players[raceinfo->playerIdInEachPosition[0]]->currentLap;
        if(laps > 0) for(int i = 0; i < scenario.playerCount; ++i) ShiftLap(*raceinfo->players[i], laps, lapCount);
    }
    else if(state.command == CMD_GIVE_ITEM) {
        Items::NewItem::Prepare();
        Item::Manager::sInstance->players[playerId].inventory.SetItem(static_cast<ItemId>(state.arg), false);
    }
}

static void ResetMemory() {
    for(int i = 0; i < 2; ++i) state.lowestMemory[i] = 0xFFFFFFFF;
}
static RaceLoadHook devLoad(ResetMemory);

//How much room is left where the race keeps karts, models and objects: if it runs out the game crashes
static void MeasureMemory() {
    const GameScene* scene = GameScene::GetCurrent();
    if(scene == nullptr) return;
    EGG::ExpHeap* const heaps[2] = { scene->structsMem1, scene->structsMem2 };
    for(int i = 0; i < 2; ++i) {
        if(heaps[i] == nullptr) continue;
        state.freeMemory[i] = heaps[i]->getTotalFreeSize();
        if(state.freeMemory[i] < state.lowestMemory[i]) state.lowestMemory[i] = state.freeMemory[i];
    }
}

static void Update() {
    state.heartbeat++;
    MeasureMemory();

    int count = 0;
    for(const Events::Event* event = Events::Mgr::Get(0); event != nullptr && count < MAX_EVENTS; event = Events::Mgr::Get(count)) {
        const char* name = event->GetName();
        int i = 0;
        for(; i < NAME_LENGTH - 1 && name[i] != '\0'; ++i) state.eventNames[count][i] = name[i];
        state.eventNames[count][i] = '\0';
        ++count;
    }
    state.eventCount = count;

    const Raceinfo* raceinfo = Raceinfo::sInstance;
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    const GameMode mode = scenario.settings.gamemode;
    const bool playing = raceinfo->stage == RACESTAGE_RACE && IsAllowed(mode);
    if(!playing) { //orders given outside a race are dropped
        state.doneNumber = state.commandNumber;
        state.lap = -1; //not in a race
        return;
    }

    const u8 playerId = static_cast<u8>(scenario.settings.hudPlayerIds[0]);
    if(state.commandNumber != state.doneNumber) {
        Run(playerId);
        state.doneNumber = state.commandNumber;
    }

#ifdef UGP_ONLINE_TEST
    if(raceinfo->raceFrames % SNAPSHOT_EVERY == 0) Snapshot(raceinfo->raceFrames);
#endif

    const RaceinfoPlayer& player = *raceinfo->players[playerId];
    const RaceinfoPlayer& first = *raceinfo->players[raceinfo->playerIdInEachPosition[0]];
    state.lap = player.currentLap;
    state.position = player.position;
    state.gap = static_cast<s32>((first.raceCompletion - player.raceCompletion) * 100.0f);
    state.activeEvent = -1;
    const Events::Event* active = Events::Mgr::GetActive();
    for(int i = 0; i < count; ++i) if(Events::Mgr::Get(i) == active) state.activeEvent = i;
}
static RaceFrameHook devFrame(Update);

}//namespace Dev
}//namespace Unhinged
