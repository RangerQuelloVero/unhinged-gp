#include <kamek.hpp>
#include <core/rvl/os/OS.hpp>
#include <MarioKartWii/KMP/KMPManager.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <PulsarSystem.hpp>
#include <Settings/Settings.hpp>
#include <Unhinged/Events/Event.hpp>
#include <Unhinged/Rules.hpp>

namespace Unhinged {
namespace Rules {

//Items word: one bit for every item taken off (by id), then the second item and the laps
static const u32 NO_SECOND_ITEM = 1 << 24;
static const u32 LAPS_SHIFT = 25;

static const u32 ITEM_COUNT = 24; //ids up to the last new item
//Ids listed in the order of the settings pages, see tools/make_pack.py
static const u8 CUSTOM_ITEMS[22] = { 0, 16, 1, 17, 2, 18,  3, 4, 5, 9, 10, 11,  6, 7, 8, 12, 13, 14,  15, 21, 22, 23 };
static const u32 DEVASTATING = 1 << 7 | 1 << 8 | 1 << 15; //blue shell, lightning, bullet bill
static const u32 SHELLS_AND_BANANAS = 1 << 0 | 1 << 1 | 1 << 2 | 1 << 16 | 1 << 17 | 1 << 18;
static const u32 SPEED = 1 << 4 | 1 << 5 | 1 << 9 | 1 << 10 | 1 << 11 | 1 << 15;
static const u32 ALL_ITEMS = (1 << ITEM_COUNT) - 1;

//Events word: one bit for every event taken off, in this order
static const int EVENT_COUNT = 6;
static const char* const EVENT_NAMES[EVENT_COUNT] =
    { "Nebbia", "Bufera", "Tornado", "Comete", "Frenesia derapata", "Pioggia oggetti" };
static const u32 LIGHT_EVENTS = 1 << 4 | 1 << 5;
static const u32 ALL_EVENTS = 0xFFFFFFFF; //also the ones without a switch of their own

enum ItemPreset { ITEMS_ALL, ITEMS_NO_DEVASTATING, ITEMS_SHELLS, ITEMS_SPEED, ITEMS_CUSTOM };
enum EventPreset { EVENTS_ALL, EVENTS_LIGHT, EVENTS_EXTREME, EVENTS_NONE, EVENTS_CUSTOM };

void Encode(u32& items, u32& events) {
    const Pulsar::Settings::Mgr& settings = Pulsar::Settings::Mgr::Get();
    const Pulsar::Settings::Type filters = Pulsar::Settings::SETTINGSTYPE_FILTERS;

    u32 custom = 0;
    for(int i = 0; i < 22; ++i) { //six to a page, 0 is on
        const Pulsar::Settings::Type page = static_cast<Pulsar::Settings::Type>(Pulsar::Settings::SETTINGSTYPE_ITEMS1 + i / 6);
        if(settings.GetSettingValue(page, i % 6) != 0) custom |= 1 << CUSTOM_ITEMS[i];
    }
    items = GetItemsOff(settings.GetSettingValue(filters, Pulsar::SETTINGFILTERS_SCROLL_ITEMS), custom);
    if(settings.GetSettingValue(filters, Pulsar::SETTINGFILTERS_RADIO_SECONDITEM) != 0) items |= NO_SECOND_ITEM;
    items |= settings.GetSettingValue(filters, Pulsar::SETTINGFILTERS_RADIO_LAPS) << LAPS_SHIFT;

    custom = 0;
    for(int i = 0; i < EVENT_COUNT; ++i) {
        if(settings.GetSettingValue(Pulsar::Settings::SETTINGSTYPE_EVENTS, i) != 0) custom |= 1 << i;
    }
    events = GetEventsOff(settings.GetSettingValue(filters, Pulsar::SETTINGFILTERS_SCROLL_EVENTS), custom);
}

u32 GetItemsOff(u8 preset, u32 custom) {
    switch(preset) {
    case ITEMS_NO_DEVASTATING: return DEVASTATING;
    case ITEMS_SHELLS: return ALL_ITEMS & ~SHELLS_AND_BANANAS;
    case ITEMS_SPEED: return ALL_ITEMS & ~SPEED;
    case ITEMS_CUSTOM: return custom;
    default: return 0;
    }
}

u32 GetEventsOff(u8 preset, u32 custom) {
    switch(preset) {
    case EVENTS_LIGHT: return ALL_EVENTS & ~LIGHT_EVENTS;
    case EVENTS_EXTREME: return LIGHT_EVENTS;
    case EVENTS_NONE: return ALL_EVENTS;
    case EVENTS_CUSTOM: return custom;
    default: return 0;
    }
}

u32 GetItemBit(int button) {
    return 1 << (button < 22 ? CUSTOM_ITEMS[button] : button - 22);
}

//The words which hold for the race going on
static void GetWords(u32& items, u32& events) {
    items = 0;
    events = 0;
    const GameMode mode = Racedata::sInstance->racesScenario.settings.gamemode;
    if(mode == MODE_VS_RACE) Encode(items, events);
    else if(mode == MODE_PRIVATE_VS) { //0 until a host has sent them
        items = Pulsar::System::sInstance->netMgr.hostItemRules;
        events = Pulsar::System::sInstance->netMgr.hostEventRules;
    }
}

bool IsItemAllowed(u32 itemId) {
    u32 items, events;
    GetWords(items, events);
    return itemId >= ITEM_COUNT || (items & (1 << itemId)) == 0;
}

bool IsEventAllowed(const Events::Event& event) {
    u32 items, events;
    GetWords(items, events);
    if(events == ALL_EVENTS) return false;
    for(int i = 0; i < EVENT_COUNT; ++i) {
        if(strcmp(event.GetName(), EVENT_NAMES[i]) == 0) return (events & (1 << i)) == 0;
    }
    return true;
}

bool HasSecondItem() {
    u32 items, events;
    GetWords(items, events);
    return (items & NO_SECOND_ITEM) == 0;
}

u8 GetLaps() {
    u32 items, events;
    GetWords(items, events);
    switch((items >> LAPS_SHIFT) & 3) {
    case 1: return 10;
    case 2: return 5;
    case 3: return KMP::Manager::sInstance->stgiSection->holdersArray[0]->raw->lapCount;
    default: return 20;
    }
}

}//namespace Rules
}//namespace Unhinged
