#include <kamek.hpp>
#include <PulsarSystem.hpp>
#include <Config.hpp>
#include <Settings/SettingsParam.hpp>

namespace Pulsar {

namespace Settings {

u8 Params::radioCount[Params::pageCount] ={
    4, 5, 3, 5, 2, //menu, race, host, OTT, KO
    2, 6, 6, 6, 4, 6 //filters, items (4 pages), events
    //Add user radio count here

};
u8 Params::scrollerCount[Params::pageCount] ={ 1, 1, 1, 0, 2, 2, 0, 0, 0, 0, 0 }; //menu, race, host, OTT, KO, filters, items, events

u8 Params::buttonsPerPagePerRow[Params::pageCount][Params::maxRadioCount] = //first row is PulsarSettingsType, 2nd is rowIdx of radio
{
    { 2, 2, 3, 3, 0, 0 }, //Menu 
    { 2, 2, 2, 2, 3, 0 }, //Race
    { 2, 4, 2, 0, 0, 0 }, //Host
    { 3, 3, 2, 2, 2, 0 }, //OTT
    { 2, 2, 0, 0, 0, 0 }, //KO
    { 2, 4, 0, 0, 0, 0 }, //Filters
    { 2, 2, 2, 2, 2, 2 }, //Items 1
    { 2, 2, 2, 2, 2, 2 }, //Items 2
    { 2, 2, 2, 2, 2, 2 }, //Items 3
    { 2, 2, 2, 2, 0, 0 }, //Items 4
    { 2, 2, 2, 2, 2, 2 }, //Events
    //{}, //User
};

u8 Params::optionsPerPagePerScroller[Params::pageCount][Params::maxScrollerCount] =
{
    { 5, 7, 0, 0, 0}, //Menu 
    { 4, 0, 0, 0, 0}, //Race
    { 7, 0, 0, 0, 0}, //Host
    { 0, 0, 0, 0, 0}, //OTT
    { 4, 4, 0, 0, 0}, //KO
    { 5, 5, 0, 0, 0}, //Filters
    { 0, 0, 0, 0, 0}, //Items 1
    { 0, 0, 0, 0, 0}, //Items 2
    { 0, 0, 0, 0, 0}, //Items 3
    { 0, 0, 0, 0, 0}, //Items 4
    { 0, 0, 0, 0, 0}, //Events
    //{}, //User
};

}//namespace Settings
}//namespace Pulsar



