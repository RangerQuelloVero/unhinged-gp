#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Dev/DevMode.hpp>
#include <Unhinged/Modes.hpp>
#include <Unhinged/Rules.hpp>
#include <Unhinged/Race/LapCount.hpp>

namespace Unhinged {
namespace Events {

static const float FADE_IN_SPEED = 1.0f / 180.0f; //per frame
static const float FADE_OUT_SPEED = 1.0f / 120.0f;

Event* Event::first = nullptr;
Mgr::Planned Mgr::planned[Mgr::MAX_PLANNED];
int Mgr::plannedCount = 0;
bool Mgr::isPlanned = false;

Event::Event(Intensity intensity, MemoryCost cost) : next(first), intensity(intensity), cost(cost), active(false), strength(0.0f) {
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

//A random event of that intensity, among those which happened less in this race, and if possible
//not the same as the last of that intensity
Event* Mgr::Pick(Intensity intensity) {
    const Event* last = nullptr;
    for(int i = 0; i < plannedCount; ++i) {
        if(planned[i].event->intensity == intensity) last = planned[i].event;
    }

    //Memory already taken by the events of this race, each kind once
    int spent = 0;
    for(int i = 0; i < plannedCount; ++i) {
        int j = 0;
        while(planned[j].event != planned[i].event) ++j;
        if(j == i) spent += planned[i].event->cost;
    }

    Event* best = nullptr;
    int bestScore = 0;
    int ties = 0;
    for(Event* event = Event::first; event != nullptr; event = event->next) {
        if(event->intensity != intensity || !event->IsEnabled() || !Rules::IsEventAllowed(*event)) continue;
        int score = event == last ? 1 : 0;
        bool used = false;
        for(int i = 0; i < plannedCount; ++i) if(planned[i].event == event) { score += 2; used = true; }
        if(!used && spent + event->cost > MEMORY_BUDGET) continue; //does not fit
        if(best == nullptr || score < bestScore) {
            best = event;
            bestScore = score;
            ties = 1;
        }
        else if(score == bestScore && NextRandom(++ties) == 0) best = event;
    }
    return best;
}

//The light events which can go on together: the drift frenzy with anything light, never two others (too much
//on screen at once). Extreme events are always alone
const Event* Mgr::FindPartner(const Event& event) {
    const bool isFrenzy = strcmp(event.GetName(), "Frenesia derapata") == 0;
    const char* wanted = isFrenzy ? "Pioggia oggetti" : "Frenesia derapata";
    for(const Event* other = Event::first; other != nullptr; other = other->next) {
        if(strcmp(other->GetName(), wanted) == 0 && other->IsEnabled() && Rules::IsEventAllowed(*other)) return other;
    }
    return nullptr;
}

void Mgr::Add(int firstLap, int lastLap, Intensity intensity) {
    Event* event = Pick(intensity);
    if(event == nullptr) return;
    Planned& added = planned[plannedCount];
    added.firstLap = firstLap;
    added.lastLap = lastLap;
    added.event = event;
    added.partner = nullptr;
    if(intensity == LIGHT && NextRandom(PAIR_ONE_IN) == 0) added.partner = FindPartner(*event);
    ++plannedCount;
}

//Can be done again at any time, it gives the same plan
void Mgr::Plan() {
    plannedCount = 0;
    const RacedataSettings& settings = Racedata::sInstance->racesScenario.settings;
    //Online every console plans the same events, from the seed of the race
    if(!IsUnhingedRace(settings.gamemode)) return;
    //Scrambled, or close seeds would give similar races
    seed = Hash(GetRaceSeed());

    const int shownLaps = Race::GetShownLapCount(settings.lapCount);
    const int raceLaps = Race::GetRaceLapCount(settings.lapCount);
    //The first lap and the last one shown never have events: the ones past it come after
    const int laps = shownLaps - 2;

    //How many events: short races have room for fewer
    int count = MIN_EVENTS + NextRandom(MAX_EVENTS - MIN_EVENTS + 1);
    const int room = (laps + BREAK_LAPS) / (EVENT_LAPS + BREAK_LAPS);
    if(count > room) count = room;
    //The rare packed race, only if it fits with its short breaks
    const bool packed = NextRandom(RARE_ONE_IN) == 0 && laps >= RARE_EVENTS * EVENT_LAPS + RARE_EVENTS - 1;
    if(packed) count = RARE_EVENTS;
    if(count <= 0) return;

    //How many of them are extreme. With fewer events about half
    int extreme = count >= MIN_EVENTS ? MIN_EXTREME + NextRandom(MAX_EXTREME - MIN_EXTREME + 1) : (count + 1) / 2;
    bool hasExtreme = false;
    bool hasLight = false;
    for(Event* event = Event::first; event != nullptr; event = event->next) {
        if(!event->IsEnabled() || !Rules::IsEventAllowed(*event)) continue;
        if(event->intensity == EXTREME) hasExtreme = true;
        else hasLight = true;
    }
    if(!hasExtreme && !hasLight) return;
    if(!hasExtreme) extreme = 0;
    if(!hasLight) extreme = count;

    //Random order, without three extreme events in a row when there is a light one to put between them.
    //In a packed race not even two, as the breaks are short
    const int inARow = packed ? 2 : 3;
    Intensity order[MAX_PLANNED];
    for(int i = 0; i < count; ++i) order[i] = i < extreme ? EXTREME : LIGHT;
    bool tooMany = true;
    for(int attempt = 0; attempt < 100 && tooMany; ++attempt) {
        for(int i = count - 1; i > 0; --i) {
            const int j = NextRandom(i + 1);
            const Intensity swapped = order[i];
            order[i] = order[j];
            order[j] = swapped;
        }
        tooMany = false;
        int run = 0;
        for(int i = 0; i < count; ++i) {
            run = order[i] == EXTREME ? run + 1 : 0;
            if(run >= inARow) tooMany = true;
        }
    }

    //Laps without events: before each event and after the last one
    int gap[MAX_PLANNED + 1];
    const int shortest = packed ? 1 : BREAK_LAPS;
    for(int i = 0; i <= count; ++i) gap[i] = i == 0 || i == count ? 0 : shortest;
    int spare = laps - count * EVENT_LAPS - (count - 1) * shortest;

    //With the most events the race is full and they would always start on the same laps:
    //one break, never between two extreme events, is a lap shorter
    if(count == MAX_EVENTS) {
        int i;
        do i = 1 + NextRandom(count - 1);
        while(extreme < count && order[i] == EXTREME && order[i - 1] == EXTREME);
        --gap[i];
        ++spare;
    }

    //The spare laps go one at a time to a random stretch which is not too long yet
    while(spare > 0) {
        int left[MAX_PLANNED + 1];
        int total = 0;
        for(int i = 0; i <= count; ++i) {
            const int longest = i == 0 ? MAX_LEAD_LAPS : (i == count ? MAX_TAIL_LAPS : MAX_BREAK_LAPS);
            left[i] = gap[i] < longest ? longest - gap[i] : 0;
            total += left[i];
        }
        if(total == 0) break; //long races
        int pick = NextRandom(total);
        int i = 0;
        while(pick >= left[i]) pick -= left[i++];
        ++gap[i];
        --spare;
    }

    int lap = 2;
    for(int i = 0; i < count; ++i) {
        lap += gap[i];
        Add(lap, lap + EVENT_LAPS - 1, order[i]);
        lap += EVENT_LAPS;
    }

    //The hidden laps: from the last one shown to the one before the real last, with a lap of break between two
    lap = shownLaps;
    for(int i = 0; i < HIDDEN_EVENTS && lap < raceLaps; ++i) {
        int last = lap + EVENT_LAPS - 1;
        if(last >= raceLaps) last = raceLaps - 1;
        const Intensity intensity = !hasLight || (hasExtreme && NextRandom(2) == 0) ? EXTREME : LIGHT;
        Add(lap, last, intensity);
        lap = last + 2;
    }
}

bool Mgr::IsInRace(const Event& wanted) {
    //An event forced by the development window before the race also needs its things
    const GameMode mode = Racedata::sInstance->racesScenario.settings.gamemode;
    if(Dev::IsAllowed(mode) && Get(Dev::state.forcedEvent) == &wanted) return true;
    Plan();
    for(int i = 0; i < plannedCount; ++i) {
        if(planned[i].event == &wanted || planned[i].partner == &wanted) return true;
    }
    return false;
}

void Mgr::OnRaceFrame() {
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    const bool racing = raceinfo->stage == RACESTAGE_RACE;
    if(racing && !isPlanned) {
        Plan();
        isPlanned = true;
    }
    const int lap = racing ? raceinfo->players[raceinfo->playerIdInEachPosition[0]]->currentLap : 0;

    //The development window can replace the plan with one event, or with none
    const GameMode mode = Racedata::sInstance->racesScenario.settings.gamemode;
    const s32 forced = racing && Dev::IsAllowed(mode) ? Dev::state.forcedEvent : Dev::PLANNED_EVENTS;

    int index = 0;
    for(Event* event = Event::first; event != nullptr; event = event->next, ++index) {
        event->active = forced == index;
        for(int i = 0; i < plannedCount && forced == Dev::PLANNED_EVENTS; ++i) {
            if((planned[i].event == event || planned[i].partner == event)
                && lap >= planned[i].firstLap && lap <= planned[i].lastLap) event->active = true;
        }
        float strength = event->strength + (event->active ? FADE_IN_SPEED : -FADE_OUT_SPEED);
        if(strength < 0.0f) strength = 0.0f;
        if(strength > 1.0f) strength = 1.0f;
        event->strength = racing ? strength : 0.0f;
    }
}

const Event* Mgr::GetActive(int which) {
    for(const Event* event = Event::first; event != nullptr; event = event->next) {
        if(event->active && which-- == 0) return event;
    }
    return nullptr;
}

const Event* Mgr::Get(int index) {
    if(index < 0) return nullptr;
    const Event* event = Event::first;
    while(event != nullptr && index-- > 0) event = event->next;
    return event;
}

static RaceLoadHook eventsLoad(Mgr::OnRaceLoad);
static RaceFrameHook eventsFrame(Mgr::OnRaceFrame);

}//namespace Events
}//namespace Unhinged
