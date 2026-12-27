#include <cassert>
#include <fstream>
#include <string>
#include "two_fronts/mk1_motion.hpp"

struct Color {
	uint8_t r, g, b;
};

int main()
{
	using namespace devilution::two_fronts;
	for (uint8_t id = 0; id < 9; ++id)
		assert(UsesMk1Motion(id) == (id == 6));
	assert(!UsesMk1Motion(255));
	static_assert(Mk1IdleFrames == 1 && Mk1WalkFrames == 8);
	static_assert(Mk1FrameWidth == 32 && Mk1FrameHeight == 40);
	for(uint8_t weapon=0;weapon<16;++weapon){
        assert(MarineArmorFromGraphic(weapon)==MarineArmorSkin::Light);
        assert(MarineArmorFromGraphic(0x10|weapon)==MarineArmorSkin::Medium);
        assert(MarineArmorFromGraphic(0x20|weapon)==MarineArmorSkin::Heavy);
        assert(MarineArmorFromGraphic(0xF0|weapon)==MarineArmorSkin::Light);
    }
    assert(std::string(MarineArmorAssetDir(MarineArmorSkin::Light))=="mk1");
    assert(std::string(MarineArmorAssetDir(MarineArmorSkin::Medium))=="mk2");
    assert(std::string(MarineArmorAssetDir(MarineArmorSkin::Heavy))=="mk3");
    for(auto skin:{MarineArmorSkin::Light,MarineArmorSkin::Medium,MarineArmorSkin::Heavy}){
        const std::string root=std::string("assets/two_fronts/")+MarineArmorAssetDir(skin)+"/motion/";
        std::ifstream palette(root+"palette.rgb",std::ios::binary|std::ios::ate);
        assert(palette.tellg()==768);
        for(auto visual:MarineVisualNames)
            for(auto state:{"idle","walk","attack","hit","block","cast","death"}){
                std::ifstream frame(root+visual+"_"+state+".clx",std::ios::binary);
                assert(frame.good());
            }
    }
    std::array<uint8_t, 768> rgb {};
	std::array<Color, 256> target {};
	target[5] = { 10, 11, 12 };
	target[130] = { 10, 11, 12 };
	target[131] = target[130];
	rgb[3] = 10;
	rgb[4] = 11;
	rgb[5] = 12;
	const auto result = Mk1PaletteTranslation(rgb, target);
	assert(result[1] == 130);
	for (uint8_t value : result)
		assert(value >= 128);
}
