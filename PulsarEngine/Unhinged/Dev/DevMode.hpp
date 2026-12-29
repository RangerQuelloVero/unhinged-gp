#ifndef _UNHINGED_DEVMODE_
#define _UNHINGED_DEVMODE_
#include <kamek.hpp>

//Testing helpers, driven by the window of tools/dev.py: it finds State in Dolphin's memory and writes in it.
//Without the window nothing changes. Offline GP and VS only. The layout is mirrored in tools/dev.py

namespace Unhinged {
namespace Dev {

static const s32 PLANNED_EVENTS = -1; //forcedEvent: the events of the race, as usual
static const s32 REAL_GAP = -1; //forcedGap: the roulette uses the real distance
static const s32 FIRST_PLACE = -2; //forcedGap: the roulette treats the player as 1st

enum Command {
    CMD_NONE,
    CMD_SHIFT_LAP, //arg: laps to add to the player, negative to go back
    CMD_LAST_LAP, //everyone forward until 1st is on the last lap
    CMD_GIVE_ITEM //arg: item id
};

static const int MAX_EVENTS = 8;
static const int NAME_LENGTH = 16;

struct State {
    char magic[16]; //0x0
    u32 heartbeat; //0x10, frames of race, tells the window which copy is the live one
    //written by the window
    s32 forcedEvent; //0x14, PLANNED_EVENTS, the index of an event, or MAX_EVENTS for none
    s32 forcedGap; //0x18, hundredths of a lap
    u32 commandNumber; //0x1c, changes when there is a new command
    u32 command; //0x20
    s32 arg; //0x24
    //written by the game
    u32 doneNumber; //0x28
    s32 lap; //0x2c
    s32 position; //0x30
    s32 gap; //0x34, hundredths of a lap from 1st
    s32 activeEvent; //0x38, -1 for none
    u32 boxes; //0x3c, item boxes taken by the player
    u32 lastChances[7]; //0x40, for each label, in thousandths
    u32 eventCount; //0x5c
    char eventNames[MAX_EVENTS][NAME_LENGTH]; //0x60
};

extern State state;

}//namespace Dev
}//namespace Unhinged
#endif
