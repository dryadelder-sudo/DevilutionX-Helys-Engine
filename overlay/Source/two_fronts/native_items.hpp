#pragma once
#include "tables/itemdat.h"
#include "two_fronts/sono_laser.hpp"
#include "two_fronts/helys_unique.hpp"
#include "two_fronts/defense.hpp"
#include "two_fronts/mk1_motion.hpp"
namespace devilution::two_fronts {
inline constexpr int SonoMappingBase = 20000;
inline constexpr int SonoCursorBase = ICURS_TF_PISTOL;
inline constexpr int HorizonItemBase = IDI_TF_PISTOL + int(WeaponCount);
inline constexpr int HorizonMappingBase = SonoMappingBase + int(WeaponCount);
inline constexpr int HorizonUniqueMappingBase = HelysUniqueMappingBase + 2 * int(WeaponCount);
inline constexpr int ResonanceItemIndex = HorizonItemBase + 3;
inline constexpr int ResonanceMapping = HorizonMappingBase + 3;
inline constexpr int ResonanceUniqueMapping = HorizonUniqueMappingBase + 6;
constexpr bool IsResonanceItem(int idx) { return idx == ResonanceItemIndex; }
constexpr bool IsResonanceMapping(int idx) { return idx == ResonanceMapping; }
constexpr bool IsResonanceUniqueMapping(int idx) { return idx == ResonanceUniqueMapping; }
inline int ResonanceUniqueIndex() {
    const auto it=UniqueItemMappingIdsToIndices.find(ResonanceUniqueMapping);
    return it==UniqueItemMappingIdsToIndices.end()?-1:it->second;
}
inline bool IsResonanceUnique(int idx,int uid) { return IsResonanceItem(idx)&&uid>=0&&uid==ResonanceUniqueIndex(); }
inline constexpr int DefenseItemBase=ResonanceItemIndex+1;
inline constexpr int DefenseMappingBase=ResonanceMapping+1;
inline constexpr int DefenseUniqueMappingBase=ResonanceUniqueMapping+1;
inline constexpr int DefenseItemCount=5;
constexpr bool IsDefenseItem(int idx) {return idx>=DefenseItemBase&&idx<DefenseItemBase+DefenseItemCount;}
constexpr bool IsDefenseMapping(int idx) {return idx>=DefenseMappingBase&&idx<DefenseMappingBase+DefenseItemCount;}
constexpr bool IsDefenseUniqueMapping(int idx) {return idx>=DefenseUniqueMappingBase&&idx<DefenseUniqueMappingBase+DefenseItemCount;}
inline int DefenseUniqueIndex(int idx) {
    if(!IsDefenseItem(idx))return -1;
    const auto it=UniqueItemMappingIdsToIndices.find(DefenseUniqueMappingBase+idx-DefenseItemBase);
    return it==UniqueItemMappingIdsToIndices.end()?-1:it->second;
}
inline DefenseKind DefenseItemKind(int idx,int uid) {
    return IsDefenseItem(idx)&&uid>=0&&uid==DefenseUniqueIndex(idx)?static_cast<DefenseKind>(idx-DefenseItemBase):DefenseKind::None;
}
constexpr bool IsHorizonItem(int idx) { return idx >= HorizonItemBase && idx < HorizonItemBase + 3; }
constexpr bool IsHorizonMapping(int idx) { return idx >= HorizonMappingBase && idx < HorizonMappingBase + 3; }
// T1/T2 remain ordinary/enchantable. Only T3 has either unique.
inline constexpr int HorizonUniqueItem = HorizonItemBase + 2;
inline constexpr int HorizonUniqueCount = 2;
constexpr bool IsHorizonUniqueMapping(int idx) { return idx >= HorizonUniqueMappingBase && idx < HorizonUniqueMappingBase + HorizonUniqueCount; }
inline int HorizonUniqueIndex(int idx, UniqueSeries series) {
    if (idx != HorizonUniqueItem || series == UniqueSeries::None) return -1;
    auto it = UniqueItemMappingIdsToIndices.find(HorizonUniqueMappingBase + (series == UniqueSeries::Standard ? 1 : 0));
    return it == UniqueItemMappingIdsToIndices.end() ? -1 : it->second;
}
inline UniqueSeries HorizonSeries(int idx, int uid) {
    if (!IsHorizonItem(idx) || uid < 0 || static_cast<size_t>(uid) >= UniqueItems.size()) return UniqueSeries::None;
    for (auto s : {UniqueSeries::SuperRare, UniqueSeries::Standard})
        if (HorizonUniqueIndex(idx,s) == uid) return s;
    return UniqueSeries::None;
}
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
