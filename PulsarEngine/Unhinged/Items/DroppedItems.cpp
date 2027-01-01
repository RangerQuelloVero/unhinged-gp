#include <kamek.hpp>
#include <MarioKartWii/Item/ItemManager.hpp>
#include <MarioKartWii/Item/Obj/ObjProperties.hpp>
#include <MarioKartWii/Kart/KartCollision.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <Unhinged/Events/ItemRainEvent.hpp>
#include <Unhinged/Modes.hpp>

//The game lets bullet bills, lightnings, bloopers, POWs, megas and golden mushrooms fly out of a player who is hit,
//but they never stay on the road and touching them does nothing. Here they stay, and touching one uses it.
//Thunder clouds are left out: a cloud lying on the road would follow a player by itself

namespace Unhinged {
namespace Items {

static const ItemObjId PICKUPS[] = { OBJ_LIGHTNING, OBJ_MEGA_MUSHROOM, OBJ_BLOOPER, OBJ_POW_BLOCK,
    OBJ_GOLDEN_MUSHROOM, OBJ_BULLET_BILL };
//How many of each kind can be on the road: the game keeps room for one or two, which would block their normal use.
//Each place costs memory even when empty, so there are many only when the item rain is coming
static const u32 ON_ROAD = 3;
static const u32 ON_ROAD_RAIN = 8;

//Has to be done before the game makes the objects
static void LoadObjPropertiesWithPickups() {
    Item::LoadObjProperties();
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return;
    const u32 onRoad = Events::IsItemRainInRace() ? ON_ROAD_RAIN : ON_ROAD;
    for(int i = 0; i < sizeof(PICKUPS) / sizeof(PICKUPS[0]); ++i) {
        Item::ObjProperties& properties = Item::ObjProperties::objProperties[PICKUPS[i]];
        properties.canFallOnTheGround = true;
        properties.limit = onRoad;
        properties.competitionLimit = onRoad;
        properties.capacity = onRoad;
        properties.capacity2 = onRoad;
    }
}
kmCall(0x8079933c, LoadObjPropertiesWithPickups);

//Uses an item without taking away what the player is holding: each use takes one from the inventory
static void Use(Item::Player& player, void (Item::Player::*use)()) {
    ++player.inventory.currentItemCount;
    (player.*use)();
}

//Replaces the function of the game for touching these objects, which does nothing. -1 is "no damage"
static int Touch(Kart::Collision& collision, Item::Obj& obj) {
    if(!IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)) return -1;
    Item::Player& player = Item::Manager::sInstance->players[collision.GetPlayerIdx()];
    if(player.isRemote) return -1; //its own console does it and tells the others
    switch(obj.itemObjId) {
        case OBJ_LIGHTNING: Use(player, &Item::Player::UseThunder); break;
        case OBJ_MEGA_MUSHROOM: Use(player, &Item::Player::UseMegaMushroom); break;
        case OBJ_BLOOPER: Use(player, &Item::Player::UseBlooper); break;
        case OBJ_POW_BLOCK: Use(player, &Item::Player::UsePow); break;
        case OBJ_GOLDEN_MUSHROOM: Use(player, &Item::Player::UseMushroom); break; //a single boost
        case OBJ_BULLET_BILL: Use(player, &Item::Player::UseBullet); break;
        default: break;
    }
    return -1;
}
kmBranch(0x80573170, Touch);

}//namespace Items
}//namespace Unhinged
