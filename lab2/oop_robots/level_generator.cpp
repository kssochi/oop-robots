#include "level_generator.h"

#include <stdexcept>

#include "cell.h"
#include "status_kind.h"

namespace robots {

RobotFactory LevelGenerator::Generate(GameField& field, RandomGenerator& random,
                                      int spawn_interval) const {
	for (int attempt = 0; attempt < kGenerationAttempts; ++attempt) {
		field.GenerateRandomCells(random);
		const auto positions = FactoryPositions(field);
		if (positions.empty()) {
			continue;
		}

		const int index = random.GetInt(0, static_cast<int>(positions.size()) - 1);
		const Position origin = positions[index];
		RobotFactory factory(origin, spawn_interval);
		for (int dy = 0; dy < RobotFactory::kSize; ++dy) {
			for (int dx = 0; dx < RobotFactory::kSize; ++dx) {
				field.set_passable(origin.x + dx, origin.y + dy, false);
			}
		}
		if (HasSpawnCell(field, factory) && HasConnectedPaths(field)) {
			GenerateCellStatuses(field, random);
			return factory;
		}
	}
	throw std::runtime_error("Could not generate a level");
}

std::vector<Position> LevelGenerator::FactoryPositions(
    const GameField& field) const {
	std::vector<Position> positions;
	for (int y = 0; y <= field.height() - RobotFactory::kSize; ++y) {
		for (int x = 0; x <= field.width() - RobotFactory::kSize; ++x) {
			if (CanPlaceFactory(field, {x, y})) {
				positions.push_back({x, y});
			}
		}
	}
	return positions;
}

bool LevelGenerator::CanPlaceFactory(const GameField& field,
                                     Position position) const {
	for (int dy = 0; dy < RobotFactory::kSize; ++dy) {
		for (int dx = 0; dx < RobotFactory::kSize; ++dx) {
			if (!field.IsPassable({position.x + dx, position.y + dy})) {
				return false;
			}
		}
	}
	return true;
}

bool LevelGenerator::HasSpawnCell(const GameField& field,
                                  const RobotFactory& factory) const {
	for (const Position cell : factory.NeighboringCells()) {
		if (field.IsPassable(cell)) {
			return true;
		}
	}
	return false;
}

bool LevelGenerator::HasConnectedPaths(const GameField& field) const {
	int walkable_count = 0;
	Position first_cell;
	for (int y = 0; y < field.height(); ++y) {
		for (int x = 0; x < field.width(); ++x) {
			if (field.IsPassable({x, y})) {
				first_cell = {x, y};
				++walkable_count;
			}
		}
	}
	if (walkable_count == 0) {
		return false;
	}

	std::vector<std::vector<bool>> visited(field.height(),
	                                       std::vector<bool>(field.width()));
	std::vector<Position> queue{first_cell};
	visited[first_cell.y][first_cell.x] = true;
	for (std::size_t index = 0; index < queue.size(); ++index) {
		const Position current = queue[index];
		for (const Position direction : kCardinalDirections) {
			const Position next{current.x + direction.x, current.y + direction.y};
			if (field.IsPassable(next) && !visited[next.y][next.x]) {
				visited[next.y][next.x] = true;
				queue.push_back(next);
			}
		}
	}
	return queue.size() == static_cast<std::size_t>(walkable_count);
}

void LevelGenerator::GenerateCellStatuses(GameField& field,
                                          RandomGenerator& random) const {
	constexpr int kPercentScale = 100;
	constexpr int kNoStatusPercent = 80;
	constexpr int kOneStatusPercent = 15;

	for (int y = 0; y < field.height(); ++y) {
		for (int x = 0; x < field.width(); ++x) {
			if (!field.IsPassable({x, y})) {
				continue;
			}
			const int roll = random.GetInt(1, kPercentScale);
			if (roll <= kNoStatusPercent) {
				continue;
			}

			const bool two_statuses = roll > kNoStatusPercent + kOneStatusPercent;
			const int status_count = two_statuses ? Cell::kMaxStatuses : 1;
			for (int number = 0; number < status_count; ++number) {
				const auto kind = static_cast<StatusKind>(
				    random.GetInt(0, static_cast<int>(StatusKind::kCount) - 1));
				field.AddCellStatus(x, y, kind);
			}
		}
	}
}

}  