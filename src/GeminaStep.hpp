#pragma once

namespace gemina {
inline int bounceSlot(int slot, int lo, int hi, int& direction) {
	if (lo >= hi || slot < lo || slot > hi) return lo;
	if (slot == lo) direction = 1;
	if (slot == hi) direction = -1;
	return slot + direction;
}
}
