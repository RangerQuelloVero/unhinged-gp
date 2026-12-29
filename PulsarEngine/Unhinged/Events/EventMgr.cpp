#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/Event.hpp>

namespace Unhinged {
namespace Events {

static const float FADE_IN_SPEED = 1.0f / 180.0f; //per frame
static const float FADE_OUT_SPEED = 1.0f / 120.0f;

Event* Event::first = nullptr;
Mgr::Planned Mgr::planned[Mgr::MAX_PLANNED];
int Mgr::plannedCount = 0;
bool Mgr::isPlanned = false;

Event::Event() : next(first), active(false), strength(0.0f) {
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

//Done when the race starts: by then the number of laps is final
void Mgr::Plan() {
    isPlanned = true;
    const RacedataSettings& settings = Racedata::sInstance->racesScenario.settings;
    //Offline only until the events can be synchronised
    if(settings.gamemode != MODE_GRAND_PRIX && settings.gamemode != MODE_VS_RACE) return;
    seed = settings.randomSeed;

    //The first and the last lap never have events
    const int laps = settings.lapCount - 2;
    int count = EVENTS_PER_RACE > MAX_PLANNED ? MAX_PLANNED : EVENTS_PER_RACE;
    if(count > laps) count = laps;

    int enabled = 0;
    for(Event* event = Event::first; event != nullptr; event = event->next) if(event->IsEnabled()) ++enabled;
    if(enabled == 0) return;

    //Split the race evenly and place one event in each part, so they never overlap
    for(int i = 0; i < count; ++i) {
        const int start = laps * i / count;
        const int size = laps * (i + 1) / count - start;
        const int length = EVENT_LAPS > size ? size : EVENT_LAPS;
        const int choices = size > length ? size - length : 1; //leaves a lap before the next event

        int pick = NextRandom(enabled);
        Event* event = Event::first;
        while(!event->IsEnabled() || pick-- > 0) event = event->next;

        //Not the same event twice in a row, when there is more than one
        if(enabled > 1 && i > 0 && event == planned[i - 1].event) {
            do { event = event->next != nullptr ? event->next : Event::first; } while(!event->IsEnabled());
        }

        planned[i].firstLap = 2 + start + NextRandom(choices);
        planned[i].lastLap = planned[i].firstLap + length - 1;
        planned[i].event = event;
        ++plannedCount;
    }
}

void Mgr::OnRaceFrame() {
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    const bool racing = raceinfo->stage == RACESTAGE_RACE;
    if(racing && !isPlanned) Plan();
    const int lap = racing ? raceinfo->players[raceinfo->playerIdInEachPosition[0]]->currentLap : 0;

    for(Event* event = Event::first; event != nullptr; event = event->next) {
        event->active = false;
        for(int i = 0; i < plannedCount; ++i) {
            if(planned[i].event == event && lap >= planned[i].firstLap && lap <= planned[i].lastLap) event->active = true;
        }
        float strength = event->strength + (event->active ? FADE_IN_SPEED : -FADE_OUT_SPEED);
        if(strength < 0.0f) strength = 0.0f;
        if(strength > 1.0f) strength = 1.0f;
        event->strength = racing ? strength : 0.0f;
    }
}

static RaceLoadHook eventsLoad(Mgr::OnRaceLoad);
static RaceFrameHook eventsFrame(Mgr::OnRaceFrame);

}//namespace Events
}//namespace Unhinged
