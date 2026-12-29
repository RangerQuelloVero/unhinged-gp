#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Dev/DevMode.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Items/NewItem.hpp>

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

static void Update() {
    state.heartbeat++;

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
    const bool playing = raceinfo->stage == RACESTAGE_RACE && (mode == MODE_GRAND_PRIX || mode == MODE_VS_RACE);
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
