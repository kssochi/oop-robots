#ifndef OOP_ROBOTS_SAVE_SYSTEM_H_
#define OOP_ROBOTS_SAVE_SYSTEM_H_
#include <fstream>
#include <filesystem>
#include <iomanip>
#include <limits>
#include <sstream>
#include <type_traits>
#include <stdexcept>
#include <string>
#include "game.h"
#include "fixed_levels.h"
namespace robots {
class SaveSystem {
 public:
	template<class Strategy>
	void Save(const Game<Strategy>& game, const std::string& path) const {
		ValidateProgress(game.level(), game.rewarded_rank(), game.movement(), game.modifiers());
		const std::filesystem::path temporary = path + ".tmp";
		try {
			std::ofstream out(temporary);
			if (!out) { throw std::runtime_error("Cannot open temporary save file"); }
			out << kSaveMagic << ' ' << Strategy::kMode << ' ' << game.number() << ' ' << game.turn() << ' '
			    << game.movement() << ' ' << game.rewarded_rank() << ' ' << game.ability_used() << ' '
			    << game.difficulty() << ' ' << game.modifiers() << '\n';
			if constexpr (std::is_same_v<Strategy, FixedLevels>) {
				out << std::quoted(game.strategy().definition()) << '\n';
			}
			WriteLevel(out, game.level());
			out.close();
			if (!out) { throw std::runtime_error("Cannot write save file"); }
			std::filesystem::rename(temporary, path);
		} catch (...) {
			std::error_code error;
			std::filesystem::remove(temporary, error);
			throw;
		}
	}
	int Mode(const std::string& path) const;
	template<class Strategy>
	Game<Strategy> Load(const std::string& path) const {
		std::ifstream in(path);
		const bool has_robot_ids = CheckHeader(in, Strategy::kMode);
		const int number = Read(in, 1, std::numeric_limits<int>::max());
		const int turn = Read(in, 1, std::numeric_limits<int>::max());
		const int movement = Read(in, 0, kMaxSavedSpeed);
		const int rank = Read(in, 1, std::numeric_limits<int>::max());
		const bool used = Read(in, 0, 1) != 0;
		const int difficulty = Read(in, kMinDifficulty, kMaxDifficulty);
		const unsigned modifiers = static_cast<unsigned>(Read(in, 0, kAllDifficultyModifiers));
		Strategy strategy = ReadStrategy<Strategy>(in);
		const int expected_difficulty = strategy.LevelDifficulty(number, difficulty);
		if constexpr (std::is_same_v<Strategy, FixedLevels>) {

			strategy.Create(number, difficulty);
		}
		Level level = ReadLevel(in, has_robot_ids);
		if (level.difficulty() != expected_difficulty) { throw std::runtime_error("Invalid saved difficulty"); }
		ValidateProgress(level, rank, movement, modifiers);
		std::string extra;
		if ((in >> extra) || !in.eof()) { throw std::runtime_error("Trailing data"); }
		return Game<Strategy>(std::move(strategy), difficulty, modifiers, std::move(level),
		                      number, turn, movement, rank, used);
	}
 private:
	template<class Strategy>
	Strategy ReadStrategy(std::istream& in) const {
		if constexpr (std::is_same_v<Strategy, FixedLevels>) {
			std::string definition;
			if (!(in >> std::quoted(definition)) || definition.size() > kMaxDefinitionLength) {
				throw std::runtime_error("Invalid saved fixed maps");
			}
			std::istringstream input(definition);
			return FixedLevels(input);
		} else {
			return Strategy{};
		}
	}
	static constexpr const char* kSaveMagic = "ROBOTS3V3";
	static constexpr const char* kPreviousSaveMagic = "ROBOTS3V2";
	static constexpr std::size_t kMaxDefinitionLength = 1000000;
	static constexpr int kMaxSavedSpeed = 1000000;
	static constexpr int kMaxSavedUpgrades = 1000000;
	static constexpr int kPersistentStatusCount = static_cast<int>(StatusKind::kItem);
	void ValidateProgress(const Level& level, int rank, int movement, unsigned modifiers) const;
	int Read(std::istream& in, int minimum, int maximum) const;
	std::pair<int, bool> ReadHeader(std::istream& in) const;
	bool CheckHeader(std::istream& in, int mode) const;
	void WriteLevel(std::ostream& out, const Level& level) const;
	Level ReadLevel(std::istream& in, bool has_robot_ids) const;
	void WriteRobot(std::ostream& out, const Robot& robot) const;
	Robot ReadRobot(std::istream& in, int width, int height) const;
};
}
#endif
