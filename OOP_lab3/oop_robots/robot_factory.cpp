#include "robot_factory.h"
#include "robot_creator.h"

#include <limits>
#include <stdexcept>

namespace robots {

RobotFactory::RobotFactory(Position position, int spawn_interval, int turns_since_spawn)
    : position_(position), spawn_interval_(spawn_interval), turns_since_spawn_(turns_since_spawn) {
	constexpr int kLastPosition = std::numeric_limits<int>::max() - kSize - 1;
	if (position.x < 0 || position.y < 0 || position.x > kLastPosition ||
	    position.y > kLastPosition || spawn_interval <= 0 ||
	    turns_since_spawn < 0 || turns_since_spawn > spawn_interval) {
		throw std::invalid_argument("Invalid factory position or spawn interval");
	}
}

std::vector<Position> RobotFactory::NeighboringCells() const {
	std::vector<Position> cells;
	for (int y = position_.y - 1; y <= position_.y + kSize; ++y) {
		for (int x = position_.x - 1; x <= position_.x + kSize; ++x) {
			if (IsAdjacentCell({x, y})) {
				cells.push_back({x, y});
			}
		}
	}
	return cells;
}

bool RobotFactory::OccupiesCell(int x, int y) const {
	return x >= position_.x && x - position_.x < kSize && y >= position_.y &&
	       y - position_.y < kSize;
}

bool RobotFactory::IsAdjacentCell(Position cell) const {
	const long long dx = static_cast<long long>(cell.x) - position_.x;
	const long long dy = static_cast<long long>(cell.y) - position_.y;
	return ((dx == -1 || dx == kSize) && dy >= 0 && dy < kSize) ||
	       ((dy == -1 || dy == kSize) && dx >= 0 && dx < kSize);
}

void RobotFactory::AdvanceTurn() {
	if (!CanSpawn()) {
		++turns_since_spawn_;
	}
}

bool RobotFactory::CanSpawn() const {
	return turns_since_spawn_ >= spawn_interval_;
}

void RobotFactory::ResetSpawnTimer() { turns_since_spawn_ = 0; }

Robot RobotFactory::CreateEnemy(Position cell, RandomGenerator& random, int rank) const {
	if (!CanSpawn() || !IsAdjacentCell(cell)) {
		throw std::logic_error("Factory cannot spawn a robot here");
	}
	return RobotCreator().Create(Robot::Role::kEnemy, cell, random, rank);
}

}
