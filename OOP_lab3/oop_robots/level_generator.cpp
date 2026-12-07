#include "level_generator.h"

#include <stdexcept>
#include <algorithm>

#include "cell.h"
#include "status_kind.h"

namespace robots {

RobotFactory LevelGenerator::Generate(GameField& field, RandomGenerator& random,
                                      int spawn_interval, int difficulty) const {
	if (difficulty < 1) { throw std::invalid_argument("Invalid difficulty"); }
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
		if (HasSpawnCell(field, factory) && field.HasConnectedPaths()) {
			GenerateCellStatuses(field, random, difficulty);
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

void LevelGenerator::GenerateCellStatuses(GameField& field,
                                          RandomGenerator& random, int difficulty) const {
	constexpr int kInitialStatusPercent = 20;
	constexpr int kStatusIncrease = 5;
	constexpr int kMaximumStatusPercent = 70;
	constexpr int kPercentScale = 100;
	constexpr int kTwoStatusChance = 25;
	std::vector<Position> cells;
	for (int y = 0; y < field.height(); ++y) {
		for (int x = 0; x < field.width(); ++x) {
			if (field.IsPassable({x, y})) { cells.push_back({x, y}); }
		}
	}
	const int percent = kInitialStatusPercent + std::min(difficulty - 1,
	    (kMaximumStatusPercent - kInitialStatusPercent) / kStatusIncrease) * kStatusIncrease;
	const int count = std::min(static_cast<int>(cells.size()),
	    field.width() * field.height() * percent / kPercentScale);
	for (int index = 0; index < count; ++index) {
		const int other = random.GetInt(index, static_cast<int>(cells.size()) - 1);
		std::swap(cells[index], cells[other]);
		const Position position = cells[index];
		const int status_count = random.GetInt(1, kPercentScale) <= kTwoStatusChance ? Cell::kMaxStatuses : 1;
		for (int number = 0; number < status_count; ++number) {
			const auto kind = static_cast<StatusKind>(
			    random.GetInt(0, static_cast<int>(StatusKind::kCount) - 1));
			field.AddCellStatus(position.x, position.y, kind);
		}
	}
}

}
