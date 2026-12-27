#include <cassert>
#include <fstream>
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
    constexpr auto light=MarineArmorColor(MarineArmorSkin::Light,32,108,196);
    constexpr auto medium=MarineArmorColor(MarineArmorSkin::Medium,32,108,196);
    constexpr auto heavy=MarineArmorColor(MarineArmorSkin::Heavy,32,108,196);
    static_assert(light[0]==32&&light[1]==108&&light[2]==196);
    static_assert(medium[1]==196&&medium[2]>150);
    static_assert(heavy[1]==196&&heavy[2]<50);
    for(auto skin:{MarineArmorSkin::Light,MarineArmorSkin::Medium,MarineArmorSkin::Heavy})
        assert((MarineArmorColor(skin,104,104,104)==std::array<uint8_t,3>{104,104,104}));
    std::array<uint8_t,768> original{};
    std::ifstream palette("assets/two_fronts/mk1/motion/palette.rgb",std::ios::binary);
    palette.read(reinterpret_cast<char *>(original.data()),original.size());
    assert(palette.gcount()==static_cast<std::streamsize>(original.size()));
    assert(MarineArmorPalette(original,MarineArmorSkin::Light)==original);
    const auto ion=MarineArmorPalette(original,MarineArmorSkin::Medium);
    const auto flight=MarineArmorPalette(original,MarineArmorSkin::Heavy);
    assert(ion!=original&&flight!=original&&ion!=flight);
    unsigned changed=0,neutral=0;
    for(unsigned i=0;i<256;++i){
        if(original[3*i]==original[3*i+1]&&original[3*i]==original[3*i+2]){
            ++neutral;
            for(unsigned c=0;c<3;++c)assert(ion[3*i+c]==original[3*i+c]&&flight[3*i+c]==original[3*i+c]);
        }
        changed+=ion[3*i]!=original[3*i]||ion[3*i+1]!=original[3*i+1]||ion[3*i+2]!=original[3*i+2];
    }
    assert(neutral>0&&changed>0);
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
