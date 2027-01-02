#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Item/ItemPlayer.hpp>
#include <MarioKartWii/Item/ItemSlot.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <Unhinged/Items/ItemTable.hpp>
#include <Unhinged/Items/Reserve.hpp>
#include <Unhinged/Dev/DevMode.hpp>
#include <Unhinged/Modes.hpp>
#include <Unhinged/Rules.hpp>

namespace Unhinged {
namespace Items {

static const int CPU_MAX_GAP = 65; //CPUs never get the items meant for players who are far behind
static const u32 PRECISION = 64; //keeps the decimals when a label is split between its items

static Item::ItemSlotData* itemSlot; //of this race, known after the first box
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

//The distances alone were tuned on a full room. In a smaller one the place in the race corrects them a little: the
//back gets more than its distance says and those just behind the 1st a little less. The distance stays what counts:
//a group that is still together gets nothing special, and who has been left behind gets the help wherever they are
static const int SECOND_PLACE_WEIGHT = 85; //percent of the distance that counts for the 2nd...
static const int LAST_PLACE_WEIGHT = 125; //...and for the last; the places in between are in proportion

static int ScaleToRoom(int gap, u8 position) {
    const int players = Racedata::sInstance->racesScenario.playerCount;
    if(players < 3 || position < 2) return gap; //in a duel the distance says it all
    const int weight = SECOND_PLACE_WEIGHT + (LAST_PLACE_WEIGHT - SECOND_PLACE_WEIGHT) * (position - 2) / (players - 2);
    const int scaled = gap * weight / 100;
    return scaled > 200 ? 200 : scaled;
}

//Online the game counts the boxes of each player and past the 16th gives a mushroom every other time, past the 21st
//every time. Three laps never get there, twenty do: the count is not kept anymore
kmWrite32(0x807ba078, 0x60000000);

//Takes the place of the game's choice when a player goes through an item box
static ItemId PickItem(Item::ItemSlotData* slot, u16 boxType, u8 position, bool isHuman, bool noTriples, Item::Player* player) {
    itemSlot = slot;
    const RacedataSettings& settings = Racedata::sInstance->racesScenario.settings;
    //Battles and special item boxes keep the original rules for now
    if(!IsUnhingedRace(settings.gamemode) || boxType != 0) {
        return slot->DecideItem(boxType, position, isHuman, noTriples, player);
    }

    const u8 playerId = player->id;
    bool isFirst = Raceinfo::sInstance->playerIdInEachPosition[0] == playerId;
    int gap = ScaleToRoom(GetGapToFirst(playerId), Raceinfo::sInstance->players[playerId]->position);
    //The development window can pretend the player is somewhere else
    if(isHuman && Dev::IsAllowed(settings.gamemode) && Dev::state.forcedGap != Dev::REAL_GAP) {
        isFirst = Dev::state.forcedGap == Dev::FIRST_PLACE;
        gap = isFirst ? 0 : Dev::state.forcedGap;
    }
    if(!isHuman && gap > CPU_MAX_GAP) gap = CPU_MAX_GAP;

    //The two steps the distance is in between of
    int step = 0;
    while(step < GAP_COUNT - 2 && gap >= GapSteps[step + 1]) step++;
    const u32 fromStart = gap - GapSteps[step];
    const u32 toEnd = GapSteps[step + 1] - gap;

    //Online each console picks for its own player and the game tells the others which item it is. The new items
    //are left out there: what they do is not sent to the other consoles
    const bool online = IsOnlineRace(settings.gamemode);
    const int newItems = NewItem::Count();

    u32 shares[CAT_COUNT];
    for(int i = 0; i < CAT_COUNT; ++i) shares[i] = 0;
    for(int i = 0; i < ITEM_TOTAL; ++i) shares[ItemTable[i].category] += ItemTable[i].share;
    for(int i = 0; i < newItems; ++i) shares[NewItem::Get(i).category] += NewItem::Get(i).share;

    //The original items first, then the new ones
    u32 weights[ITEM_TOTAL + NewItem::MAX_ITEMS];
    u8 ids[ITEM_TOTAL + NewItem::MAX_ITEMS];
    u32 total = 0;
    const int count = ITEM_TOTAL + newItems;
    for(int i = 0; i < count; ++i) {
        const NewItem* added = i < ITEM_TOTAL ? static_cast<const NewItem*>(nullptr) : &NewItem::Get(i - ITEM_TOTAL);
        const u8 category = added == nullptr ? ItemTable[i].category : added->category;
        const u32 share = added == nullptr ? ItemTable[i].share : added->share;
        ids[i] = added == nullptr ? static_cast<u8>(i) : added->id;

        weights[i] = 0;
        if(share == 0 || !Rules::IsItemAllowed(ids[i])) continue;
        if(isFirst && (added == nullptr ? ItemTable[i].notFirst : added->notFirst || (online && added->notFirstOnline))) continue;
        if(noTriples && i >= TRIPLE_GREEN_SHELL && i < ITEM_TOTAL) continue;
        if(added == nullptr && ItemTable[i].cooldown != COOLDOWN_NONE && slot->itemSpawnTimers[ItemTable[i].cooldown] != 0) continue;
        if(!Item::Manager::IsThereCapacityForItem(static_cast<ItemId>(ids[i]))) continue;

        const u8* chances = CategoryWeights[category];
        const u32 chance = isFirst ? chances[0] * (fromStart + toEnd) : chances[step + 1] * toEnd + chances[step + 2] * fromStart;
        weights[i] = chance * share * PRECISION / shares[category];
        total += weights[i];
    }
    if(total == 0) {
        //The filters can leave nothing for this distance: then any item they allow, all as likely
        for(int i = 0; i < count; ++i) {
            const bool isNotFirst = i < ITEM_TOTAL ? ItemTable[i].notFirst : NewItem::Get(i - ITEM_TOTAL).notFirst;
            const bool allowed = Rules::IsItemAllowed(ids[i]) && !(isFirst && isNotFirst)
                && !(i < ITEM_TOTAL ? ItemTable[i].share == 0 : NewItem::Get(i - ITEM_TOTAL).share == 0)
                && Item::Manager::IsThereCapacityForItem(static_cast<ItemId>(ids[i]));
            weights[i] = allowed ? 1 : 0;
            total += weights[i];
        }
        if(total == 0) return MUSHROOM;
    }
    if(isHuman) { //for the development window: how likely each label was for this box, in thousandths
        u32 labels[CAT_COUNT];
        const int shown = sizeof(Dev::state.lastChances) / sizeof(u32); //the window has no room for the random label
        for(int i = 0; i < CAT_COUNT; ++i) labels[i] = 0;
        for(int i = 0; i < count; ++i) labels[i < ITEM_TOTAL ? ItemTable[i].category : NewItem::Get(i - ITEM_TOTAL).category] += weights[i] / 16;
        for(int i = 0; i < shown; ++i) Dev::state.lastChances[i] = labels[i] * 1000 / (total / 16 + 1);
        Dev::state.boxes++;
    }

    u32 roll = NextRandom(total);
    for(int i = 0; i < count; ++i) {
        if(roll < weights[i]) return static_cast<ItemId>(ids[i]);
        roll -= weights[i];
    }
    return MUSHROOM;
}
kmCall(0x807ba160, PickItem);

void ForgetItemSlot() { itemSlot = nullptr; }

ItemId PickReserveItem(Item::Player& player) {
    if(itemSlot == nullptr) return ITEM_NONE;
    const u8 position = Raceinfo::sInstance->players[player.id]->position;
    return PickItem(itemSlot, 0, position, player.isHuman, false, &player);
}

}//namespace Items
}//namespace Unhinged
