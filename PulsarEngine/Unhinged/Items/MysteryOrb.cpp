#include <kamek.hpp>
#include <MarioKartWii/Kart/KartDamage.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <Unhinged/Items/Behaviours.hpp>
#include <Unhinged/Items/NewItem.hpp>
#include <Unhinged/Modes.hpp>

//Mystery Orb: a random effect when used

namespace Unhinged {
namespace Items {

static const int SPIN_OUT = -1;

struct Effect {
    int item; //original item whose effect happens, or SPIN_OUT
    u8 weight;
    u8 firstWeight; //same for 1st place, 0 disables it
};

//Only items that work without being thrown or kept in the inventory
static const Effect effects[] = {
    { MUSHROOM, 30, 25 },
    { STAR, 20, 0 },
    { MEGA_MUSHROOM, 15, 0 },
    { BULLET_BILL, 10, 0 },
    { SPIN_OUT, 10, 60 }, //risky for 1st place, who should not gain from it
};
static const int EFFECT_COUNT = sizeof(effects) / sizeof(effects[0]);

static const int MAX_PLAYERS = 24;
static u32 seed;
static u32 uses[MAX_PLAYERS]; //orbs used by each player in this race

//volatile: see BubbleShield.cpp
static void ResetUses() { for(int i = 0; i < MAX_PLAYERS; ++i) static_cast<volatile u32&>(uses[i]) = 0; }
static RaceLoadHook resetUses(ResetUses);

static int PickEffect(u8 playerId) {
    const Raceinfo* raceinfo = Raceinfo::sInstance;
    //Online every console has to get the same effect: it depends only on the race, the player and how many
    //orbs they have used, and the 1st place table is not needed because 1st cannot get the orb there
    const bool online = IsOnlineRace(Racedata::sInstance->racesScenario.settings.gamemode);
    const bool isFirst = !online && raceinfo->playerIdInEachPosition[0] == playerId;
    u32 total = 0;
    for(int i = 0; i < EFFECT_COUNT; ++i) total += isFirst ? effects[i].firstWeight : effects[i].weight;

    seed = seed * 1664525 + 1013904223 + raceinfo->raceFrames;
    u32 roll = (seed >> 8) % total;
    if(online) roll = Hash(GetRaceSeed() + playerId * 7919 + uses[playerId % MAX_PLAYERS]++ * 104729) % total;
    for(int i = 0; i < EFFECT_COUNT; ++i) {
        const u32 weight = isFirst ? effects[i].firstWeight : effects[i].weight;
        if(roll < weight) return effects[i].item;
        roll -= weight;
    }
    return MUSHROOM;
}

class MysteryOrb : public NewItem {
public:
    //the icon takes the place of the feather's, which this mod does not use
    MysteryOrb() : NewItem("feather", CAT_MEDIUM_SPEED, 3, false) { this->notFirstOnline = true; }

    void OnUse(Item::Player& player) const override {
        const int effect = PickEffect(player.id);
        if(effect == SPIN_OUT) {
            player.inventory.RemoveItems(1);
            DamageType applied;
            //0 is the banana spin; attacker 0xC so that no items are lost
            player.GetDamage().SetDamage(static_cast<DamageType>(0), 0, false, &applied, 0xC, 1);
        }
        else behaviours[effect].useFunction(player); //also removes the orb
    }
};
static MysteryOrb mysteryOrb;

}//namespace Items
}//namespace Unhinged
