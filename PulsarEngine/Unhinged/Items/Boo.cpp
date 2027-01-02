#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Kart/KartManager.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Kart/KartPlayer.hpp>
#include <MarioKartWii/Kart/KartStatus.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/RaceInfo/RaceInfo.hpp>
#include <Unhinged/Items/Boo.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <Unhinged/Modes.hpp>

//Boo: for a few seconds you are a ghost and take from a rival the item which suits your position best. What being a ghost
//looks like and what goes through it is in BooGhost.cpp.
//Online each console changes only the players it drives: the one of the rival takes the item away, the one of
//the user hands it over. Both pick with the same rule, but from their own copy of who holds what, so in rare
//cases they can disagree

namespace Unhinged {
namespace Items {

//Longer up front, where it serves as a defence
static const u32 GHOST_FRAMES_FRONT = 10 * 60;
static const u32 GHOST_FRAMES_MIDDLE = 8 * 60;
static const u32 GHOST_FRAMES_BACK = 7 * 60;
static const u32 DELIVERY_FRAMES = 60; //from the theft to when the item arrives
static const int MAX_PLAYERS = 24;
static const u32 OFFROAD_PROOF = 0x80; //bit of Kart::Status::bitfield1

struct Ghost {
    u32 until; //race frame at which it stops being a ghost
    u32 deliverAt;
    u32 uses; //in this race
    u32 stolenCount; //0 when there is nothing to hand over
    u32 start; //of the search for a rival
    ItemId stolen;
    bool isSearching; //nobody had an item yet
};
static Ghost ghosts[MAX_PLAYERS];

//volatile: see BubbleShield.cpp
static void Reset() {
    for(int i = 0; i < MAX_PLAYERS; ++i) {
        static_cast<volatile u32&>(ghosts[i].until) = 0;
        static_cast<volatile u32&>(ghosts[i].uses) = 0;
        static_cast<volatile u32&>(ghosts[i].stolenCount) = 0;
        static_cast<volatile bool&>(ghosts[i].isSearching) = false;
    }
}
static RaceLoadHook reset(Reset);

u32 GhostFramesLeft(u8 playerId) {
    if(playerId >= MAX_PLAYERS) return 0;
    const u32 now = Raceinfo::sInstance->raceFrames;
    return ghosts[playerId].until > now ? ghosts[playerId].until - now : 0;
}

//Only an item sitting in the window: one which is being held, used or rolled stays where it is
static bool CanBeRobbed(const Item::Player& player) {
    const Item::PlayerInventory& inventory = player.inventory;
    return inventory.currentItemId != ITEM_NONE && inventory.currentItemCount > 0 && !inventory.hasGolden
        && (player.bitfield & 0x1000) == 0;
}

//Which items a Boo is after depends on where its user is in the race: up front it looks for something to
//defend with, in the middle for a bit of everything, at the back for what makes up ground or hits hard.
//0 means that item is never taken from there. In the order of the ids
struct Worth {
    u8 front;
    u8 middle;
    u8 back;
};
static const Worth WORTH[] = {
    { 80, 20, 5 },   //green shell
    { 60, 55, 15 },  //red shell
    { 90, 15, 3 },   //banana
    { 70, 10, 2 },   //fake item box
    { 30, 35, 25 },  //mushroom
    { 0, 60, 75 },   //triple mushroom
    { 40, 40, 20 },  //bob-omb
    { 0, 20, 10 },   //blue shell: it only ever goes for whoever is first
    { 0, 0, 90 },    //lightning
    { 0, 50, 85 },   //star
    { 0, 45, 88 },   //golden mushroom
    { 0, 65, 70 },   //mega mushroom
    { 0, 30, 20 },   //blooper
    { 0, 40, 35 },   //POW block
    { 0, 25, 8 },    //thunder cloud
    { 0, 0, 100 },   //bullet bill
    { 85, 35, 10 },  //triple green shell
    { 50, 70, 35 },  //triple red shell
    { 95, 25, 5 },   //triple banana
    { 0, 0, 0 },     //unused
    { 0, 0, 0 },     //no item
    { 20, 30, 20 },  //mystery orb
    { 75, 45, 25 },  //bubble shield
    { 10, 25, 15 },  //Boo
    { 60, 35, 10 },  //banana shell
    { 0, 45, 50 },   //mushroom shell
};

enum Zone { FRONT, MIDDLE, BACK };

//Front is the first quarter of the race, back the last third: 1-3 and 9-12 with twelve karts
static Zone ZoneOf(u8 playerId) {
    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    const u32 position = Raceinfo::sInstance->players[playerId]->position;
    if((position - 1) * 4 < playerCount) return FRONT;
    if(position * 3 > playerCount * 2) return BACK;
    return MIDDLE;
}

static u32 WorthOf(const Item::PlayerInventory& inventory, Zone zone) {
    u32 id = inventory.currentItemId;
    if(inventory.currentItemCount == 1) { //a triple with one left is worth as much as a single one
        if(id == TRIPLE_MUSHROOM) id = MUSHROOM;
        else if(id == TRIPLE_GREEN_SHELL) id = GREEN_SHELL;
        else if(id == TRIPLE_RED_SHELL) id = RED_SHELL;
        else if(id == TRIPLE_BANANA) id = BANANA;
    }
    if(id >= sizeof(WORTH) / sizeof(WORTH[0])) return 0;
    if(zone == FRONT) return WORTH[id].front;
    if(zone == BACK) return WORTH[id].back;
    return WORTH[id].middle;
}

//Takes the most wanted item among the rivals; between equal ones, the first found starting from a random rival
static void Steal(u8 userId) {
    const u32 playerCount = Racedata::sInstance->racesScenario.playerCount;
    const Zone zone = ZoneOf(userId);
    Ghost& ghost = ghosts[userId];
    Item::Player* victim = nullptr;
    u32 best = 0;
    for(u32 i = 0; i < playerCount; ++i) {
        const u32 id = (ghost.start + i) % playerCount;
        if(id == userId || id >= MAX_PLAYERS || GhostFramesLeft(id) > 0) continue;
        Item::Player& rival = Item::Manager::sInstance->players[id];
        if(!CanBeRobbed(rival)) continue;
        const u32 worth = WorthOf(rival.inventory, zone);
        if(worth > best) {
            victim = &rival;
            best = worth;
        }
    }
    if(victim == nullptr) return;

    ghost.stolen = victim->inventory.currentItemId;
    ghost.stolenCount = victim->inventory.currentItemCount;
    ghost.deliverAt = Raceinfo::sInstance->raceFrames + DELIVERY_FRAMES;
    ghost.isSearching = false;
    if(!victim->isRemote) victim->inventory.RemoveItems(victim->inventory.currentItemCount);
}

//Gives the stolen item once the window is free
static void HandOver(u8 playerId, Ghost& ghost) {
    Item::Player& player = Item::Manager::sInstance->players[playerId];
    if(player.isRemote) {
        ghost.stolenCount = 0;
        return;
    }
    if(player.inventory.currentItemId != ITEM_NONE) return;
    player.inventory.SetItem(ghost.stolen, false);
    player.inventory.currentItemCount = ghost.stolenCount;
    ghost.stolenCount = 0;
}

//A ghost does not feel the ground off the road, set as the game does for a star
static void RideOverAnything(u8 playerId) {
    if(Kart::Manager::sInstance == nullptr) return;
    const Kart::Pointers& pointers = Kart::Manager::sInstance->players[playerId]->pointers;
    if(pointers.kartMovement->offroadInvincibilityFrames < 2) pointers.kartMovement->offroadInvincibilityFrames = 2;
    pointers.kartStatus->bitfield1 |= OFFROAD_PROOF;
}

static void UpdateGhosts() {
    if(Item::Manager::sInstance == nullptr) return;
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    const u32 now = Raceinfo::sInstance->raceFrames;
    //Online the consoles would not find the same rival if they kept looking
    const bool online = IsOnlineRace(scenario.settings.gamemode);
    for(u32 id = 0; id < scenario.playerCount && id < MAX_PLAYERS; ++id) {
        Ghost& ghost = ghosts[id];
        if(ghost.until <= now) {
            ghost.isSearching = false;
            ghost.stolenCount = 0; //no room for it in all that time: it is lost
            continue;
        }
        RideOverAnything(id);
        if(ghost.isSearching && !online) Steal(id);
        if(ghost.stolenCount != 0 && now >= ghost.deliverAt) HandOver(id, ghost);
    }
}
static RaceFrameHook updateGhosts(UpdateGhosts);

class Boo : public NewItem {
public:
    //the icon takes the place of the second feather's, which this mod does not use
    Boo() : NewItem(23, "feather_2", CAT_DEFENSE, 2, false) {}

    void OnUse(Item::Player& player) const override {
        player.inventory.RemoveItems(1);
        if(player.id >= MAX_PLAYERS) return;
        Ghost& ghost = ghosts[player.id];
        const Zone zone = ZoneOf(player.id);
        ghost.until = Raceinfo::sInstance->raceFrames
            + (zone == FRONT ? GHOST_FRAMES_FRONT : zone == BACK ? GHOST_FRAMES_BACK : GHOST_FRAMES_MIDDLE);
        ghost.stolenCount = 0;
        ghost.isSearching = true;
        ghost.start = Hash(GetRaceSeed() + player.id * 7919 + ghost.uses++ * 104729);
        Steal(player.id);
    }
};
static Boo boo;

}//namespace Items
}//namespace Unhinged
