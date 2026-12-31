#include <kamek.hpp>
#include <MarioKartWii/Kart/KartMovement.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <PulsarSystem.hpp>
#include <Unhinged/Modes.hpp>

//Thunder cloud: when it strikes, its holder either shrinks as with a lightning or turns mega.
//The further back they are, the likelier the mega

namespace Unhinged {
namespace Items {

struct CloudOdds {
    u8 lastPosition; //up to this position...
    u8 megaChance; //...the chance of a mega is this, out of 100
};
static const CloudOdds odds[] = { { 1, 20 }, { 5, 35 }, { 9, 70 }, { 24, 90 } };
static const int ODDS_COUNT = sizeof(odds) / sizeof(odds[0]);

static const int MAX_PLAYERS = 24;
static u32 strikes[MAX_PLAYERS]; //clouds that have struck each player in this race

//volatile: see BubbleShield.cpp
static void ResetStrikes() { for(int i = 0; i < MAX_PLAYERS; ++i) static_cast<volatile u32&>(strikes[i]) = 0; }
static RaceLoadHook resetStrikes(ResetStrikes);

//Every console works out the strike by itself: the result depends only on the race, the player and how many
//clouds have struck them
static bool IsMega(u8 playerId) {
    const u8 position = Raceinfo::sInstance->players[playerId]->position;
    const u32 strike = strikes[playerId % MAX_PLAYERS]++;
    const u32 roll = Hash(GetRaceSeed() + 0x5eed + playerId * 7919 + strike * 104729) % 100;
    int i = 0;
    while(i < ODDS_COUNT - 1 && position > odds[i].lastPosition) ++i;
    return roll < odds[i].megaChance;
}

static void Strike(Kart::Movement& movement, int frames, int unk0, int unk1) {
    //battles keep the rule of the pack
    const bool mega = IsUnhingedRace(Racedata::sInstance->racesScenario.settings.gamemode)
        ? IsMega(movement.GetPlayerIdx())
        : Pulsar::System::sInstance->IsContext(Pulsar::PULSAR_MEGATC);
    if(mega) movement.ActivateMega();
    else movement.ApplyLightningEffect(frames, unk0, unk1);
}
kmCall(0x80580630, Strike);

}//namespace Items
}//namespace Unhinged
