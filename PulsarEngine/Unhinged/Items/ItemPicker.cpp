#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Item/ItemPlayer.hpp>
#include <MarioKartWii/Item/ItemSlot.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <Unhinged/Items/CustomItem.hpp>
#include <Unhinged/Items/ItemTable.hpp>

namespace Unhinged {
namespace Items {

static const int CPU_MAX_GAP = 65; //CPUs never get the items meant for players who are far behind
static const u32 PRECISION = 64; //keeps the decimals when a label is split between its items

static u32 seed;
static u32 NextRandom(u32 limit) {
    //the race frame makes two races with the same seed play differently
    seed = seed * 1664525 + 1013904223 + Raceinfo::sInstance->raceFrames;
    return (seed >> 8) % limit;
}

//Distance from 1st place, in hundredths of a lap
static int GetGapToFirst(u8 playerId) {
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    const u8 first = raceinfo->playerIdInEachPosition[0];
    const float laps = raceinfo->players[first]->raceCompletion - raceinfo->players[playerId]->raceCompletion;
    if(laps <= 0.0f) return 0;
    if(laps >= 2.0f) return 200;
    return static_cast<int>(laps * 100.0f);
}

//Takes the place of the game's choice when a player goes through an item box
static ItemId PickItem(Item::ItemSlotData* slot, u16 boxType, u8 position, bool isHuman, bool noTriples, Item::Player* player) {
    const RacedataSettings& settings = Racedata::sInstance->racesScenario.settings;
    CustomItem::SetHeld(player->id, -1);
    //Battles, online and special item boxes keep the original rules for now
    if((settings.gamemode != MODE_GRAND_PRIX && settings.gamemode != MODE_VS_RACE) || boxType != 0) {
        return slot->DecideItem(boxType, position, isHuman, noTriples, player);
    }

    const u8 playerId = player->id;
    const bool isFirst = Raceinfo::sInstance->playerIdInEachPosition[0] == playerId;
    int gap = GetGapToFirst(playerId);
    if(!isHuman && gap > CPU_MAX_GAP) gap = CPU_MAX_GAP;

    //The two steps the distance is in between of
    int step = 0;
    while(step < GAP_COUNT - 2 && gap >= GapSteps[step + 1]) step++;
    const u32 fromStart = gap - GapSteps[step];
    const u32 toEnd = GapSteps[step + 1] - gap;

    u32 shares[CAT_COUNT];
    for(int i = 0; i < CAT_COUNT; ++i) shares[i] = 0;
    for(int i = 0; i < ITEM_TOTAL; ++i) shares[ItemTable[i].category] += ItemTable[i].share;
    for(int i = 0; i < CustomItem::Count(); ++i) shares[CustomItem::Get(i).category] += CustomItem::Get(i).share;

    //The original items first, then the new ones
    u32 weights[ITEM_TOTAL + CustomItem::MAX_ITEMS];
    u32 total = 0;
    const int count = ITEM_TOTAL + CustomItem::Count();
    for(int i = 0; i < count; ++i) {
        const CustomItem* custom = i < ITEM_TOTAL ? static_cast<const CustomItem*>(nullptr) : &CustomItem::Get(i - ITEM_TOTAL);
        const int game = custom == nullptr ? i : custom->host; //the item the game will actually handle
        const u8 category = custom == nullptr ? ItemTable[i].category : custom->category;
        const u32 share = custom == nullptr ? ItemTable[i].share : custom->share;

        weights[i] = 0;
        if(share == 0) continue;
        if(isFirst && (custom == nullptr ? ItemTable[i].notFirst : custom->notFirst)) continue;
        if(noTriples && game >= TRIPLE_GREEN_SHELL) continue;
        if(custom == nullptr && ItemTable[i].cooldown != COOLDOWN_NONE && slot->itemSpawnTimers[ItemTable[i].cooldown] != 0) continue;
        if(!Item::Manager::IsThereCapacityForItem(static_cast<ItemId>(game))) continue;

        const u8* chances = CategoryWeights[category];
        const u32 chance = isFirst ? chances[0] * (fromStart + toEnd) : chances[step + 1] * toEnd + chances[step + 2] * fromStart;
        weights[i] = chance * share * PRECISION / shares[category];
        total += weights[i];
    }
    if(total == 0) return MUSHROOM;

    u32 roll = NextRandom(total);
    for(int i = 0; i < count; ++i) {
        if(roll < weights[i]) {
            if(i < ITEM_TOTAL) return static_cast<ItemId>(i);
            CustomItem::SetHeld(playerId, i - ITEM_TOTAL);
            return CustomItem::Get(i - ITEM_TOTAL).host;
        }
        roll -= weights[i];
    }
    return MUSHROOM;
}
kmCall(0x807ba160, PickItem);

}//namespace Items
}//namespace Unhinged
