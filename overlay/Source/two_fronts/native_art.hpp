#pragma once
#include <string>
#include <algorithm>

#include "engine/load_clx.hpp"
#include "engine/assets.hpp"
#include "utils/log.hpp"
#include "engine/palette.h"
#include "engine/render/clx_render.hpp"
#include "two_fronts/mk1_motion.hpp"
#include "two_fronts/material_combat.hpp"

namespace devilution::two_fronts {
template<class Sprite>
void TranslateHelysPalette(Sprite &sprite,const char *path)
{
    std::array<uint8_t,768> rgb{};
    size_t size;
    auto handle=OpenAsset(path,size);
    if(!handle.ok()||size!=rgb.size()||!handle.read(rgb.data(),rgb.size()))app_fatal("Invalid Helys item palette");
    const auto translation=Mk1PaletteTranslation(rgb,logical_palette);
    ClxApplyTrans(sprite,translation.data());
}


template <class Sprite>
void TranslateMk1Motion(Sprite &sprite, MarineArmorSkin armor = MarineArmorSkin::Light)
{
	std::array<uint8_t, 768> rgb {};
	size_t size;
	const std::string path=std::string("two_fronts\\")+MarineArmorAssetDir(armor)+"\\motion\\palette.rgb";
	auto handle = OpenAsset(path.c_str(), size);
	if (!handle.ok() || size != rgb.size() || !handle.read(rgb.data(), rgb.size()))
		app_fatal("Invalid MK1 motion palette");
	const auto translation = Mk1PaletteTranslation(rgb, logical_palette);
	ClxApplyTrans(sprite, translation.data());
}

template <class Sprite>
void TranslateHorizon(Sprite &sprite,bool gold=false)
{
    std::array<uint8_t,768> rgb {};
    size_t size;
    auto handle=OpenAsset("two_fronts\\event_horizon\\palette.rgb",size);
    if (!handle.ok() || size!=rgb.size() || !handle.read(rgb.data(),rgb.size())) app_fatal("Invalid Horizon palette");
    if(gold)for(unsigned i=1;i<256;++i) {
        const auto c=EnergyMaterial({rgb[i*3],rgb[i*3+1],rgb[i*3+2],255},true);
        std::copy_n(c.begin(),3,rgb.begin()+i*3);
    }
    const auto translation=Mk1PaletteTranslation(rgb,logical_palette);
    ClxApplyTrans(sprite,translation.data());
}

// The source palette is separate from the MK1 body palette.
template <class Sprite>
void TranslateSonoLaser(Sprite &sprite,bool impact=false)
{
	std::array<uint8_t, 768> rgb {};
	size_t size;
	auto handle = OpenAsset(impact?R"(two_fronts\sono_laser\impact_palette.rgb)":R"(two_fronts\sono_laser\palette.rgb)", size);
	if (!handle.ok() || size != rgb.size() || !handle.read(rgb.data(), rgb.size()))
		app_fatal("Invalid SonoLaser palette");
	const auto translation = Mk1PaletteTranslation(rgb, logical_palette);
	ClxApplyTrans(sprite, translation.data());
}

} // namespace devilution::two_fronts
