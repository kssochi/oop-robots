#include "fixed_levels.h"
#include "difficulty_modifier.h"
#include "robot_creator.h"
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace robots {
FixedLevels::FixedLevels(const std::string& path) {
	std::ifstream input(path);
	if (!input) { throw std::runtime_error("Cannot open fixed levels file"); }
	ReadDefinition(input);
}
FixedLevels::FixedLevels(std::istream& input) { ReadDefinition(input); }
void FixedLevels::ReadDefinition(std::istream& input) {
	std::ostringstream buffer;
	buffer << input.rdbuf();
	definition_ = buffer.str();
	std::istringstream data(definition_);
	if (!(data >> count_) || count_ < 1 || count_ > kMaxFixedLevels) {
		throw std::runtime_error("Invalid fixed levels file");
	}
}
int FixedLevels::LevelDifficulty(int number, int difficulty) const {
	if (number < 1 || number > count_ || difficulty < kMinDifficulty || difficulty > kMaxDifficulty) {
		throw std::invalid_argument("Invalid fixed level parameters");
	}
	return difficulty;
}
Level FixedLevels::Create(int number, int difficulty) const {
	LevelDifficulty(number, difficulty);
	std::istringstream input(definition_);
	int count = 0;
	if (!(input >> count) || count != count_) {
		throw std::runtime_error("Invalid fixed level number");
	}
	std::optional<Level> selected;
	RandomGenerator random;
	for (int current = 1; current <= count; ++current) {
		int width, height, fx, fy;
		if (!(input >> width >> height >> fx >> fy)) { throw std::runtime_error("Invalid level header"); }
		GameField field(width, height);
		RobotFactory factory({fx, fy}, RobotFactory::kDefaultSpawnInterval);
		RobotCreator creator;
		std::vector<Robot> actors;
		int players = 0;
		for (int y = 0; y < height; ++y) {
			std::string row;
			if (!(input >> row) || row.size() != static_cast<std::size_t>(width)) {
				throw std::runtime_error("Invalid map row");
			}
			for (int x = 0; x < width; ++x) {
				const char symbol = row[x];
				const Position position{x, y};
				if (symbol == '#' || symbol == 'F') { field.set_passable(x, y, false); }
				else if (symbol >= '0' + Cell::kNormalMovementCost &&
				         symbol <= '0' + Cell::kMaxMovementCost) {
					field.set_movement_cost(x, y, symbol - '0');
				}
				else if (symbol == 's') { field.AddCellStatus(x, y, StatusKind::kSlow); }
				else if (symbol == 'P') {
					++players;
					actors.insert(actors.begin(), creator.Create(Robot::Role::kPlayer, position, random));
				}
				else if (symbol == 'T') { actors.push_back(creator.Create(Robot::Role::kTeammate, position, random)); }
				else if (symbol == 'E') {
					actors.push_back(creator.Create(Robot::Role::kEnemy, position, random, difficulty));
				} else if (symbol != '.') { throw std::runtime_error("Unknown map symbol"); }
				if ((symbol == 'F') != factory.OccupiesCell(x, y)) { throw std::runtime_error("Invalid factory map"); }
			}
		}
		if (players != 1) { throw std::runtime_error("Expected one player"); }
		Level level(std::move(field), std::move(factory), std::move(actors), difficulty);
		if (level.CountEnemies() == 0) { throw std::runtime_error("Expected enemies"); }
		if (current == number) { selected.emplace(std::move(level)); }
	}
	std::string extra;
	if (!selected || (input >> extra)) { throw std::runtime_error("Invalid fixed levels file"); }
	return std::move(*selected);
}
}
