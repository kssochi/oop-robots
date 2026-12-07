#ifndef OOP_ROBOTS_LEVEL_GENERATOR_H_
#define OOP_ROBOTS_LEVEL_GENERATOR_H_

#include <vector>

#include "game_field.h"
#include "position.h"
#include "random_generator.h"
#include "robot_factory.h"

namespace robots {

class LevelGenerator {
 public:
	RobotFactory Generate(GameField& field, RandomGenerator& random,
	                      int spawn_interval) const;

 private:
	static constexpr int kGenerationAttempts = 1000;

	std::vector<Position> FactoryPositions(const GameField& field) const;
	bool CanPlaceFactory(const GameField& field, Position position) const;
	bool HasConnectedPaths(const GameField& field) const;
	void GenerateCellStatuses(GameField& field, RandomGenerator& random) const;
	bool HasSpawnCell(const GameField& field, const RobotFactory& factory) const;
};

}  

#endif  
