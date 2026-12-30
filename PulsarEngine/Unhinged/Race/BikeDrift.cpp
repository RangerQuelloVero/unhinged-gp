#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <Settings/Settings.hpp>
#include <Settings/SettingsParam.hpp>
#include <Network/PacketExpansion.hpp>
#include <Unhinged/Modes.hpp>
#include <Unhinged/Race/BikeDrift.hpp>

namespace Unhinged {
namespace Race {

enum Choice { CHOICE_DEFAULT, CHOICE_INSIDE, CHOICE_OUTSIDE };
static const float OUTSIDE_ANGLE = 45.0f; //degrees, for a bike made to drift outside

//Online the others' choice comes with their track vote
static u8 GetChoice(const RacedataScenario& scenario, u32 playerId) {
    if(scenario.players[playerId].playerType == PLAYER_REAL_LOCAL) {
        return Pulsar::Settings::Mgr::Get().GetSettingValue(Pulsar::Settings::SETTINGSTYPE_MENU,
            Pulsar::SETTINGMENU_RADIO_BIKEDRIFT);
    }
    if(!IsOnlineRace(scenario.settings.gamemode) || RKNet::SELECTHandler::sInstance == nullptr) return CHOICE_DEFAULT;
    const u8 aid = RKNet::Controller::sInstance->aidsBelongingToPlayerIds[playerId];
    if(aid >= 12) return CHOICE_DEFAULT; //CPU
    return Pulsar::Network::ExpSELECTHandler::Get().receivedPackets[aid].bikeDrift;
}

void ApplyBikeDrift(Kart::Stats& stats, u32 playerId) {
    if(stats.type == KART || playerId >= 12) return;
    const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
    //Ghosts of time trials must stay as they are
    if(!IsUnhingedRace(scenario.settings.gamemode)) return;
    const u8 choice = GetChoice(scenario, playerId);
    if(choice == CHOICE_DEFAULT) return;

    if(choice == CHOICE_INSIDE) {
        stats.type = INSIDE_BIKE;
        stats.targetAngle = 0.0f;
    }
    else if(stats.type == INSIDE_BIKE) {
        stats.type = OUTSIDE_BIKE;
        stats.targetAngle = OUTSIDE_ANGLE;
    }
}

}//namespace Race
}//namespace Unhinged
