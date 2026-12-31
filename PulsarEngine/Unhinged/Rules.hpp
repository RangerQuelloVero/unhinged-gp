#ifndef _UNHINGED_RULES_
#define _UNHINGED_RULES_
#include <kamek.hpp>

namespace Unhinged {
namespace Events { class Event; }

//Filters of a VS race, chosen in the settings: items, events, second item and laps. They apply to offline VS
//and to friend rooms, where the host's are sent to everyone; every other race has all of the mod
namespace Rules {

//What a preset of the settings takes off, one bit for every item id or event. custom is what Custom takes off
u32 GetItemsOff(u8 preset, u32 custom);
u32 GetEventsOff(u8 preset, u32 custom);
u32 GetItemBit(int button); //of the filter grid: 22 items, then 6 events
static const u8 PRESET_CUSTOM = 4;

//What the host sends with the start of a room. 0 means "everything as usual"
void Encode(u32& items, u32& events); //from the settings of this console

bool IsItemAllowed(u32 itemId);
bool IsEventAllowed(const Events::Event& event);
bool HasSecondItem();
u8 GetLaps(); //of an Unhinged race

}//namespace Rules
}//namespace Unhinged
#endif
