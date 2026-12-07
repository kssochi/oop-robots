#include "robot_creator.h"

#include <stdexcept>
#include "game_field.h"
#include "random_generator.h"

namespace robots {

Robot RobotCreator::Create(Robot::Role role, Position position,
                           RandomGenerator& random, int rank) const {
	if (rank < 1 || (rank != 1 && role != Robot::Role::kEnemy)) {
		throw std::invalid_argument("Invalid initial rank");
	}
	switch (role) {
		case Robot::Role::kPlayer:
			return Robot(kPlayerHealth, kPlayerAttack, kPlayerEnergy, role, position);
		case Robot::Role::kTeammate:
			return Robot(kTeammateHealth, kTeammateAttack, kTeammateEnergy, role, position);
		case Robot::Role::kEnemy: {
			Robot enemy(kEnemyHealth, kEnemyAttack, kEnemyEnergy, role, position,
			            Robot::kInitialRankThreshold, Robot::kInitialSpeed, rank);
			constexpr std::array abilities{AbilityKind::kHeal, AbilityKind::kTeleport};
			const int index = random.GetInt(0, static_cast<int>(abilities.size()) - 1);
			enemy.abilities().Learn(abilities[index]);
			return enemy;
		}
	}
	throw std::invalid_argument("Invalid robot role");
}

std::vector<Robot> RobotCreator::CreateInitialRobots(const GameField& field,
                                                    RandomGenerator& random,
                                                    int rank) const {
	std::vector<Position> cells;
	for (int y = 0; y < field.height(); ++y) {
		for (int x = 0; x < field.width(); ++x) {
			if (field.IsPassable({x, y})) { cells.push_back({x, y}); }
		}
	}
	constexpr int kFriendlyRobots = 2;
	if (cells.size() < kFriendlyRobots + kInitialEnemies) {
		throw std::runtime_error("Not enough cells for initial robots");
	}
	std::vector<Robot> robots;
	auto add_robot = [&](Robot::Role role, int initial_rank) {
		const int index = random.GetInt(0, static_cast<int>(cells.size()) - 1);
		robots.push_back(Create(role, cells[index], random, initial_rank));
		cells[index] = cells.back();
		cells.pop_back();
	};
	add_robot(Robot::Role::kPlayer, 1);
	add_robot(Robot::Role::kTeammate, 1);
	for (int i = 0; i < kInitialEnemies; ++i) {
		add_robot(Robot::Role::kEnemy, rank);
	}
	return robots;
}

}
