#include <cassert>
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
