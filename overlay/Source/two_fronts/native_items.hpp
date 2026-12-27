#pragma once
#include "tables/itemdat.h"
#include "two_fronts/sono_laser.hpp"
#include "two_fronts/helys_unique.hpp"
#include "two_fronts/mk1_motion.hpp"
namespace devilution::two_fronts {
inline constexpr int SonoMappingBase = 20000;
inline constexpr int SonoCursorBase = ICURS_TF_PISTOL;
constexpr bool IsSonoItem(int index)
{
    return index >= IDI_TF_PISTOL && index < IDI_TF_PISTOL + int(WeaponCount);
}
constexpr bool IsSonoMapping(int id)
{
    return id >= SonoMappingBase && id < SonoMappingBase + int(WeaponCount);
}
constexpr int SonoArtIndex(int cursor)
{
    return cursor >= SonoCursorBase && cursor < SonoCursorBase + int(WeaponCount) ? cursor - SonoCursorBase : -1;
}
constexpr _item_indexes SonoNativeIndex(StarterItem item)
{
    return item == StarterItem::WarriorBuckler ? IDI_WARRSHLD :
        static_cast<_item_indexes>(IDI_TF_PISTOL + static_cast<int>(item));
}
constexpr StarterItem SonoStarterItem(int index)
{
    return IsSonoItem(index) ? static_cast<StarterItem>(index - IDI_TF_PISTOL) : StarterItem::WarriorBuckler;
}
constexpr MarineVisual VisualForWeapon(StarterItem item, bool shield)
{
    if (item == StarterItem::WarriorBuckler) return shield ? MarineVisual::Shield : MarineVisual::Unarmed;
    switch (Family(item)) {
    case 0: return shield ? MarineVisual::PistolShield : MarineVisual::Pistol;
    case 1: return MarineVisual::Sniper;
    case 2: return MarineVisual::Gatling;
    default: return shield ? MarineVisual::Shield : MarineVisual::Unarmed;
    }
}
inline UniqueSeries HelysSeries(int itemIndex,int uniqueIndex)
{
    if(!IsSonoItem(itemIndex)||uniqueIndex<0||static_cast<size_t>(uniqueIndex)>=UniqueItems.size())return UniqueSeries::None;
    const auto mapping=UniqueItems[uniqueIndex].mappingId;
    for(auto series:{UniqueSeries::SuperRare,UniqueSeries::Standard})
        if(mapping==HelysUniqueMapping(SonoStarterItem(itemIndex),series))return series;
    return UniqueSeries::None;
}
inline bool IsHelysUniqueItem(int itemIndex,int uniqueIndex)
{
    return HelysSeries(itemIndex,uniqueIndex)!=UniqueSeries::None;
}
inline int HelysUniqueIndex(int itemIndex, UniqueSeries series=UniqueSeries::SuperRare)
{
    if(!IsSonoItem(itemIndex))return -1;
    const auto it=UniqueItemMappingIdsToIndices.find(HelysUniqueMapping(SonoStarterItem(itemIndex),series));
    return it==UniqueItemMappingIdsToIndices.end()?-1:it->second;
}
}
