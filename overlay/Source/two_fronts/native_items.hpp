#pragma once
#include "tables/itemdat.h"
#include "two_fronts/sono_laser.hpp"
#include "two_fronts/mk1_motion.hpp"
namespace devilution::two_fronts {
inline constexpr int SonoMappingBase = 20000;
inline constexpr int SonoCursorBase = ICURS_TF_PISTOL;
constexpr bool IsSonoItem(int index)
{
    return index >= IDI_TF_PISTOL && index <= IDI_TF_GATLING;
}
constexpr bool IsSonoMapping(int id)
{
    return id >= SonoMappingBase && id < SonoMappingBase + 3;
}
constexpr int SonoArtIndex(int cursor)
{
    return cursor >= SonoCursorBase && cursor < SonoCursorBase + 3 ? cursor - SonoCursorBase : -1;
}
constexpr _item_indexes SonoNativeIndex(StarterItem item)
{
    switch (item) {
    case StarterItem::Pistol: return IDI_TF_PISTOL;
    case StarterItem::Sniper: return IDI_TF_SNIPER;
    case StarterItem::Gatling: return IDI_TF_GATLING;
    case StarterItem::WarriorBuckler: return IDI_WARRSHLD;
    }
    return IDI_NONE;
}
constexpr StarterItem SonoStarterItem(int index)
{
    return index == IDI_TF_PISTOL ? StarterItem::Pistol :
        index == IDI_TF_SNIPER ? StarterItem::Sniper :
        index == IDI_TF_GATLING ? StarterItem::Gatling : StarterItem::WarriorBuckler;
}
constexpr MarineVisual VisualForWeapon(StarterItem item, bool shield)
{
    switch (item) {
    case StarterItem::Pistol: return shield ? MarineVisual::PistolShield : MarineVisual::Pistol;
    case StarterItem::Sniper: return MarineVisual::Sniper;
    case StarterItem::Gatling: return MarineVisual::Gatling;
    default: return shield ? MarineVisual::Shield : MarineVisual::Unarmed;
    }
}
}
