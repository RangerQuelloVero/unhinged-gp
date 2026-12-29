#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Item/ItemPlayer.hpp>
#include <MarioKartWii/Item/ItemSlot.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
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

    u32 weights[ITEM_TOTAL];
    u32 total = 0;
    for(int item = 0; item < ITEM_TOTAL; ++item) {
        const ItemInfo& info = ItemTable[item];
        weights[item] = 0;
        if(info.share == 0) continue;
        if(isFirst && info.notFirst) continue;
        if(noTriples && item >= TRIPLE_GREEN_SHELL) continue;
        if(info.cooldown != COOLDOWN_NONE && slot->itemSpawnTimers[info.cooldown] != 0) continue;
        if(!Item::Manager::IsThereCapacityForItem(static_cast<ItemId>(item))) continue;

        const u8* chances = CategoryWeights[info.category];
        const u32 chance = isFirst ? chances[0] * (fromStart + toEnd) : chances[step + 1] * toEnd + chances[step + 2] * fromStart;
        weights[item] = chance * info.share * PRECISION / shares[info.category];
        total += weights[item];
    }
    if(total == 0) return MUSHROOM;

    u32 roll = NextRandom(total);
    for(int item = 0; item < ITEM_TOTAL; ++item) {
        if(roll < weights[item]) return static_cast<ItemId>(item);
        roll -= weights[item];
    }
    return MUSHROOM;
}
kmCall(0x807ba160, PickItem);

}//namespace Items
}//namespace Unhinged
