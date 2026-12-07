#ifndef OOP_ROBOTS_CELL_H_
#define OOP_ROBOTS_CELL_H_

#include <cstddef>
#include <vector>

#include "status_kind.h"

namespace robots {

class RandomGenerator;
class Robot;

class Cell {
 public:
	static constexpr int kNormalMovementCost = 1;
	static constexpr int kMaxMovementCost = 3;
	static constexpr int kMaxStatuses = 2;

	Cell(bool passable = true, int movement_cost = kNormalMovementCost);

	bool IsPassable() const;
	void set_passable(bool value);

	int movement_cost() const;
	void set_movement_cost(int value);
	const std::vector<StatusKind>& statuses() const { return statuses_; }
	void AddStatus(StatusKind kind);
	void ApplyStatuses(Robot& robot, RandomGenerator& random);

 private:
	static constexpr int kShieldStrength = 10;

	void ApplyStatus(StatusKind kind, Robot& robot,
	                 RandomGenerator& random) const;

	bool passable_;
	int movement_cost_;
	std::vector<StatusKind> statuses_;
};

}  

#endif  
