#ifndef OOP_ROBOTS_ROBOT_FACTORY_H_
#define OOP_ROBOTS_ROBOT_FACTORY_H_

#include <vector>

#include "position.h"
#include "robot.h"

namespace robots {

class RobotFactory {
 public:
	static constexpr int kSize = 2;

	RobotFactory(Position position, int spawn_interval);
	std::vector<Position> NeighboringCells() const;
	bool OccupiesCell(int x, int y) const;
	bool IsAdjacentCell(Position cell) const;
	void AdvanceTurn();
	bool CanSpawn() const;
	void ResetSpawnTimer();
	Robot CreateEnemy(Position cell) const;
	Robot CreateInitialEnemy(Position cell) const;

 private:
	static constexpr int kEnemyHealth = 80;
	static constexpr int kEnemyAttack = 15;
	static constexpr int kEnemyEnergy = 40;

	Position position_;
	int spawn_interval_;
	int turns_since_spawn_ = 0;
};

}  

#endif  
