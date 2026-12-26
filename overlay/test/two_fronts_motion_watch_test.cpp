#include "two_fronts/motion_watch.hpp"
#include <cassert>

int main()
{
	devilution::two_fronts::MotionWatch watch;
	assert(!watch.Sample(0, 1, 25, 30, true, true));
	assert(!watch.Sample(2999, 1, 25, 30, true, true));
	assert(watch.Sample(3000, 1, 25, 30, true, true));
	assert(!watch.Sample(4000, 1, 25, 30, true, true));
	assert(!watch.Sample(5000, 1, 26, 30, true, true));
	assert(!watch.Sample(8000, 1, 26, 30, true, false));
	assert(!watch.Sample(9000, 1, 26, 30, true, true));
	assert(watch.Sample(12000, 1, 26, 30, true, true));
	assert(!watch.Sample(13000, 2, 26, 30, true, true));
	assert(!watch.Sample(16000, 2, 26, 30, false, true));
	assert(!watch.Sample(17000, 2, 26, 30, true, true));
	assert(watch.Sample(20000, 2, 26, 30, true, true));
}
