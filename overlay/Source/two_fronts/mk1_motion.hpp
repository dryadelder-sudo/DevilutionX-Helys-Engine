#pragma once

#include <array>
#include <cstdint>

#include "two_fronts/class_registry.hpp"

namespace devilution::two_fronts {

enum class MarineVisual : uint8_t {
	Unarmed, Pistol, Sniper, Gatling, Shield, PistolShield
};

inline constexpr std::array<const char *, 6> MarineVisualNames {
	"unarmed", "pistol", "sniper", "gatling", "shield", "pistol_shield"
};

// Native graphics high nibble is the usable chest armor category; the
// low nibble remains independent weapon animation. No additional save state.
enum class MarineArmorSkin : uint8_t { Light, Medium, Heavy };
inline constexpr std::array<const char *,3> MarineArmorNames{"light","medium","heavy"};
constexpr MarineArmorSkin MarineArmorFromGraphic(uint8_t graphic)
{
    switch (graphic >> 4) {
    case 1: return MarineArmorSkin::Medium;
    case 2: return MarineArmorSkin::Heavy;
    default: return MarineArmorSkin::Light;
    }
}
// Temporary color variants of the already authorized MK1 motion: recolor
// blue/purple armor hues before native-palette quantization; preserve neutral
// weapon metal, skin and unrelated highlights. No geometry/animation change.
constexpr std::array<uint8_t,3> MarineArmorColor(MarineArmorSkin skin,uint8_t r,uint8_t g,uint8_t b)
{
    if(skin==MarineArmorSkin::Light || int(b)-int(r)<16 || int(b)-int(g)<12)
        return {r,g,b};
    if(skin==MarineArmorSkin::Medium)
        return {static_cast<uint8_t>(r/2),b,static_cast<uint8_t>((unsigned(b)*3+g)/4)};
    return {static_cast<uint8_t>(r/2),b,static_cast<uint8_t>(g/3)};
}
constexpr std::array<uint8_t,768> MarineArmorPalette(std::array<uint8_t,768> rgb,MarineArmorSkin skin)
{
    for(unsigned i=0;i<256;++i){
        const auto color=MarineArmorColor(skin,rgb[3*i],rgb[3*i+1],rgb[3*i+2]);
        for(unsigned c=0;c<3;++c)rgb[3*i+c]=color[c];
    }
    return rgb;
}
constexpr bool IsArmedVisual(MarineVisual visual)
{
	return visual == MarineVisual::Pistol || visual == MarineVisual::Sniper
	    || visual == MarineVisual::Gatling || visual == MarineVisual::PistolShield;
}

inline constexpr int8_t Mk1IdleFrames = 1;
inline constexpr int8_t Mk1WalkFrames = 8;
inline constexpr int8_t Mk1HitFrames = 6;
inline constexpr int8_t Mk1BlockFrames = 6;
inline constexpr int8_t Mk1CastFrames = 6;
inline constexpr int8_t Mk1DeathFrames = 3;
constexpr int8_t Mk1AttackFrames(MarineVisual visual) { return IsArmedVisual(visual) ? 2 : 6; }
inline constexpr uint16_t Mk1FrameWidth = 32;
inline constexpr uint16_t Mk1FrameHeight = 40;
inline constexpr unsigned Mk1Scale = 2;
inline constexpr uint16_t Mk1RenderWidth = Mk1FrameWidth * Mk1Scale;
inline constexpr uint16_t Mk1RenderHeight = Mk1FrameHeight * Mk1Scale;

constexpr bool UsesMk1Motion(uint8_t classId)
{
	return FindClass(classId) != nullptr;
}

// Map the original asset palette onto the global, non-level-specific
// half of the installed game's palette. Transparent CLX skips stay skips.
template <typename Color>
std::array<uint8_t, 256> Mk1PaletteTranslation(const std::array<uint8_t, 768> &rgb, const std::array<Color, 256> &target)
{
	std::array<uint8_t, 256> result {};
	for (int i = 0; i < 256; ++i) {
		int bestError = 3 * 255 * 255 + 1;
		for (int j = 128; j < 256; ++j) {
			const int dr = rgb[3 * i] - target[j].r;
			const int dg = rgb[3 * i + 1] - target[j].g;
			const int db = rgb[3 * i + 2] - target[j].b;
			const int error = dr * dr + dg * dg + db * db;
			if (error < bestError) {
				bestError = error;
				result[i] = static_cast<uint8_t>(j);
			}
		}
	}
	return result;
}

} // namespace devilution::two_fronts
