#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Dev/DevMode.hpp>
#include <Unhinged/Modes.hpp>

namespace Unhinged {
namespace Events {

static const float FADE_IN_SPEED = 1.0f / 180.0f; //per frame
static const float FADE_OUT_SPEED = 1.0f / 120.0f;

Event* Event::first = nullptr;
Mgr::Planned Mgr::planned[Mgr::MAX_PLANNED];
int Mgr::plannedCount = 0;
bool Mgr::isPlanned = false;

Event::Event(Intensity intensity) : next(first), intensity(intensity), active(false), strength(0.0f) {
    first = this;
}

//Our own generator: seeded with the race seed it gives the same events on every console
//(needed for online) and it does not change the game's random numbers
static u32 seed;
static u32 NextRandom(u32 limit) {
    seed = seed * 1664525 + 1013904223;
    return (seed >> 16) % limit;
}

void Mgr::OnRaceLoad() {
    plannedCount = 0;
    isPlanned = false;
    for(Event* event = Event::first; event != nullptr; event = event->next) {
        event->active = false;
        event->strength = 0.0f;
    }
}

//A random event of that intensity, not the previous one when there are others
Event* Mgr::Pick(Intensity intensity, const Event* previous) {
    int count = 0;
    for(Event* event = Event::first; event != nullptr; event = event->next) {
        if(event->intensity == intensity && event->IsEnabled() && event != previous) ++count;
    }
    if(count == 0) return previous == nullptr ? static_cast<Event*>(nullptr) : Pick(intensity, nullptr);

    int pick = NextRandom(count);
    Event* event = Event::first;
    while(event->intensity != intensity || !event->IsEnabled() || event == previous || pick-- > 0) event = event->next;
    return event;
}

//Done when the race starts: by then the number of laps is final
void Mgr::Plan() {
    isPlanned = true;
    const RacedataSettings& settings = Racedata::sInstance->racesScenario.settings;
    //Online every console plans the same events, from the seed of the race
    if(!IsUnhingedRace(settings.gamemode)) return;
    seed = settings.randomSeed;

    //The first and the last lap never have events
    const int laps = settings.lapCount - 2;

    //How many of each intensity
    int extreme = MAX_EXTREME > 1 && NextRandom(2) == 0 ? MAX_EXTREME : 1;
    int light = extreme > 1 ? MAX_LIGHT_WITH_TWO_EXTREME : MAX_LIGHT - NextRandom(2);
    if(Pick(EXTREME, nullptr) == nullptr) extreme = 0;
    if(Pick(LIGHT, nullptr) == nullptr) light = 0;

    //Short races have room for fewer
    int count = extreme + light;
    while(count > 0 && count * EVENT_LAPS + (count - 1) * BREAK_LAPS > laps) {
        if(light > 0) --light;
        else --extreme;
        --count;
    }
    if(count == 0) return;

    //Random order
    Intensity order[MAX_PLANNED];
    for(int i = 0; i < count; ++i) order[i] = i < extreme ? EXTREME : LIGHT;
    for(int i = count - 1; i > 0; --i) {
        const int j = NextRandom(i + 1);
        const Intensity swapped = order[i];
        order[i] = order[j];
        order[j] = swapped;
    }

    //The laps not taken by events and breaks are spread at random before and between them
    int spare = laps - count * EVENT_LAPS - (count - 1) * BREAK_LAPS;
    //Two extreme events in a row need a longer break. With a light one between them it is long enough already
    int longBreakAt = count;
    int extra = 0;
    for(int i = 1; i < count; ++i) {
        if(order[i] == EXTREME && order[i - 1] == EXTREME) {
            longBreakAt = i;
            extra = EXTREME_BREAK_LAPS - BREAK_LAPS;
        }
    }
    if(extra > spare) extra = spare; //short races
    spare -= extra;
    int delay[MAX_PLANNED];
    for(int i = 0; i < count; ++i) {
        const int value = NextRandom(spare + 1);
        int j = i;
        for(; j > 0 && delay[j - 1] > value; --j) delay[j] = delay[j - 1];
        delay[j] = value;
    }

    const Event* previous[INTENSITY_COUNT] = { nullptr, nullptr };
    int extremeFirstLap = 0;
    for(int i = 0; i < count; ++i) {
        const int firstLap = 2 + delay[i] + i * (EVENT_LAPS + BREAK_LAPS) + (i >= longBreakAt ? extra : 0);
        Intensity intensity = order[i];
        if(intensity == EXTREME) {
            //A first extreme event which starts late is the only one: the next becomes a light one
            if(extremeFirstLap == 0) extremeFirstLap = firstLap;
            else if(extremeFirstLap >= SECOND_EXTREME_BEFORE_LAP) intensity = LIGHT;
        }

        Event* event = Pick(intensity, previous[intensity]);
        if(event == nullptr) continue;
        previous[intensity] = event;
        planned[plannedCount].firstLap = firstLap;
        planned[plannedCount].lastLap = firstLap + EVENT_LAPS - 1;
        planned[plannedCount].event = event;
        ++plannedCount;
    }
}

void Mgr::OnRaceFrame() {
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    const bool racing = raceinfo->stage == RACESTAGE_RACE;
    if(racing && !isPlanned) Plan();
    const int lap = racing ? raceinfo->players[raceinfo->playerIdInEachPosition[0]]->currentLap : 0;

    //The development window can replace the plan with one event, or with none
    const GameMode mode = Racedata::sInstance->racesScenario.settings.gamemode;
    const bool offline = mode == MODE_GRAND_PRIX || mode == MODE_VS_RACE;
    const s32 forced = racing && offline ? Dev::state.forcedEvent : Dev::PLANNED_EVENTS;

    int index = 0;
    for(Event* event = Event::first; event != nullptr; event = event->next, ++index) {
        event->active = forced == index;
        for(int i = 0; i < plannedCount && forced == Dev::PLANNED_EVENTS; ++i) {
            if(planned[i].event == event && lap >= planned[i].firstLap && lap <= planned[i].lastLap) event->active = true;
        }
        float strength = event->strength + (event->active ? FADE_IN_SPEED : -FADE_OUT_SPEED);
        if(strength < 0.0f) strength = 0.0f;
        if(strength > 1.0f) strength = 1.0f;
        event->strength = racing ? strength : 0.0f;
    }
}

const Event* Mgr::GetActive() {
    for(const Event* event = Event::first; event != nullptr; event = event->next) if(event->active) return event;
    return nullptr;
}

const Event* Mgr::Get(int index) {
    const Event* event = Event::first;
    while(event != nullptr && index-- > 0) event = event->next;
    return event;
}

static RaceLoadHook eventsLoad(Mgr::OnRaceLoad);
static RaceFrameHook eventsFrame(Mgr::OnRaceFrame);

}//namespace Events
}//namespace Unhinged
