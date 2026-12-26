#pragma once

#include <cstdint>

namespace devilution::two_fronts {

// Observational only: a pending native path with no tile progress for 3 seconds
// is a suspected stall, not proof of a collision or input bug.
class MotionWatch {
public:
	bool Sample(uint64_t now, int level, int x, int y, bool pending, bool active)
	{
		if (!pending || !active) {
			tracking_ = false;
			return false;
		}
		if (!tracking_ || level != level_ || x != x_ || y != y_ || now < since_) {
			tracking_ = true;
			level_ = level;
			x_ = x;
			y_ = y;
			since_ = now;
			reported_ = false;
			return false;
		}
		if (!reported_ && now - since_ >= 3000) {
			reported_ = true;
			return true;
		}
		return false;
	}

private:
	uint64_t since_ = 0;
	int level_ = 0, x_ = 0, y_ = 0;
	bool tracking_ = false, reported_ = false;
};

} // namespace devilution::two_fronts
