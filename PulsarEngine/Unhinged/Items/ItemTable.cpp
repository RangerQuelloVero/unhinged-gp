#include <Unhinged/Items/ItemTable.hpp>

namespace Unhinged {
namespace Items {

//Distances from 1st place, in hundredths of a lap
const u8 GapSteps[GAP_COUNT] = { 0, 15, 35, 65, 100, 200 };

//Chance of each label. Column 0 is for 1st place, column N + 1 is for the distance in GapSteps[N].
//Distances in between are blended together. Each column adds up to 100.
//Based on distance and not on position, so it works with any number of players
const u8 CategoryWeights[CAT_COUNT][GAP_COUNT + 1] = {
//     1st  0.00  0.15  0.35  0.65  1.00  2.00+
    {  48,  22,  10,   2,   0,   0,   0 }, //defense
    {  35,  39,  29,  16,   6,   0,   0 }, //light attack
    {   6,  17,  21,  20,  12,   4,   0 }, //light speed
    {   3,   8,  12,  14,  10,   4,   0 }, //medium attack
    {   0,   6,  18,  30,  33,  28,  20 }, //medium speed
    {   0,   0,   2,   8,  17,  22,  25 }, //devastating attack
    {   0,   0,   0,   2,  14,  34,  47 }, //devastating speed
    {   8,    8,    8,    8,    8,    8,    8 }, //random effect, the same for everyone
};

const ItemInfo ItemTable[ITEM_TOTAL] = { //in ItemId order
    //label, share, not for 1st, cooldown
    { CAT_LIGHT_ATTACK, 2, false, COOLDOWN_NONE },              //green shell
    { CAT_LIGHT_ATTACK, 2, false, COOLDOWN_NONE },              //red shell
    { CAT_DEFENSE, 4, false, COOLDOWN_NONE },                   //banana
    { CAT_DEFENSE, 3, false, COOLDOWN_NONE },                   //fake item box
    { CAT_LIGHT_SPEED, 1, false, COOLDOWN_NONE },               //mushroom
    { CAT_MEDIUM_SPEED, 3, true, COOLDOWN_NONE },               //triple mushroom
    { CAT_MEDIUM_ATTACK, 2, false, COOLDOWN_NONE },             //bob-omb
    { CAT_DEVASTATING_ATTACK, 2, true, COOLDOWN_BLUE_SHELL },   //blue shell
    { CAT_DEVASTATING_ATTACK, 1, false, COOLDOWN_LIGHTNING },   //lightning
    { CAT_MEDIUM_SPEED, 4, false, COOLDOWN_NONE },              //star
    { CAT_MEDIUM_SPEED, 4, false, COOLDOWN_NONE },              //golden mushroom
    { CAT_MEDIUM_SPEED, 3, false, COOLDOWN_NONE },              //mega mushroom
    { CAT_MEDIUM_ATTACK, 1, true, COOLDOWN_BLOOPER },           //blooper
    { CAT_MEDIUM_ATTACK, 1, true, COOLDOWN_POW },               //POW block
    { CAT_RANDOM, 1, false, COOLDOWN_NONE },                    //thunder cloud
    { CAT_DEVASTATING_SPEED, 1, false, COOLDOWN_NONE },         //bullet bill
    { CAT_LIGHT_ATTACK, 1, false, COOLDOWN_NONE },              //triple green shell
    { CAT_LIGHT_ATTACK, 1, false, COOLDOWN_NONE },              //triple red shell
    { CAT_DEFENSE, 2, false, COOLDOWN_NONE },                   //triple banana
};

}//namespace Items
}//namespace Unhinged
