#ifndef OOP_ROBOTS_POSITION_H_
#define OOP_ROBOTS_POSITION_H_

#include <algorithm>
#include <array>
#include <cstdlib>

namespace robots {

struct Position {
	int x = 0;
	int y = 0;

	bool operator==(Position other) const { return x == other.x && y == other.y; }
	long long DistanceTo(Position other) const {
		const long long dx = static_cast<long long>(x) - other.x;
		const long long dy = static_cast<long long>(y) - other.y;
		return std::max(std::abs(dx), std::abs(dy));
	}

	long long WalkingDistanceTo(Position other) const {
		return std::abs(static_cast<long long>(x) - other.x) +
		       std::abs(static_cast<long long>(y) - other.y);
	}
};

inline constexpr std::array<Position, 4> kCardinalDirections{
    {{0, -1}, {0, 1}, {-1, 0}, {1, 0}}};

}  

#endif 
 