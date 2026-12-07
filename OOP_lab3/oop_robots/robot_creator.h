#ifndef OOP_ROBOTS_ROBOT_CREATOR_H_
#define OOP_ROBOTS_ROBOT_CREATOR_H_

#include <vector>
#include "robot.h"

namespace robots {

class GameField;
class RandomGenerator;

class RobotCreator {
 public:
	Robot Create(Robot::Role role, Position position, RandomGenerator& random,
	             int rank = 1) const;
	std::vector<Robot> CreateInitialRobots(const GameField& field,
	                                      RandomGenerator& random, int rank) const;

 private:
	static constexpr int kPlayerHealth = 100;
	static constexpr int kPlayerAttack = 20;
	static constexpr int kPlayerEnergy = 50;
	static constexpr int kTeammateHealth = 90;
	static constexpr int kTeammateAttack = 15;
	static constexpr int kTeammateEnergy = 40;
	static constexpr int kEnemyHealth = 80;
	static constexpr int kEnemyAttack = 15;
	static constexpr int kEnemyEnergy = 40;
	static constexpr int kInitialEnemies = 2;
};

}
#endif
