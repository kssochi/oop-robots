#ifndef OOP_ROBOTS_RANDOM_LEVELS_H_
#define OOP_ROBOTS_RANDOM_LEVELS_H_
#include "level.h"
#include "game_mode.h"
#include "difficulty_modifier.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
namespace robots {
template<int LevelCount>
class RandomLevels {
	static_assert(LevelCount >= 0, "Negative level count");
 public:
	static constexpr int kMode = static_cast<int>(
	    LevelCount == 0 ? GameMode::kEndless : GameMode::kRandom);
	int Count() const { return LevelCount; }
	int LevelDifficulty(int number, int difficulty) const {
		if (number < 1 || (LevelCount != 0 && number > LevelCount) ||
		    difficulty < kMinDifficulty || difficulty > kMaxDifficulty) {
			throw std::invalid_argument("Invalid random level parameters");
		}
		return number + std::min(difficulty - 1, std::numeric_limits<int>::max() - number);
	}
	Level Create(int number, int difficulty) const {
		return Level(kDefaultWidth, kDefaultHeight, LevelDifficulty(number, difficulty));
	}
 private:
	static constexpr int kDefaultWidth = 10;
	static constexpr int kDefaultHeight = 10;
};
}
#endif
