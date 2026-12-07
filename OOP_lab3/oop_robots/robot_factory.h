#ifndef OOP_ROBOTS_ROBOT_FACTORY_H_
#define OOP_ROBOTS_ROBOT_FACTORY_H_

#include <vector>

#include "position.h"
#include "robot.h"

namespace robots {

class RandomGenerator;

class RobotFactory {
 public:
	static constexpr int kSize = 2;
	static constexpr int kDefaultSpawnInterval = 8;

	RobotFactory(Position position, int spawn_interval, int turns_since_spawn = 0);
	int spawn_interval() const { return spawn_interval_; }
	int turns_since_spawn() const { return turns_since_spawn_; }
	std::vector<Position> NeighboringCells() const;
	bool OccupiesCell(int x, int y) const;
	bool IsAdjacentCell(Position cell) const;
	Position position() const { return position_; }
	void AdvanceTurn();
	bool CanSpawn() const;
	void ResetSpawnTimer();
	Robot CreateEnemy(Position cell, RandomGenerator& random, int rank = 1) const;

 private:
	Position position_;
	int spawn_interval_;
	int turns_since_spawn_ = 0;
};

}

#endif
