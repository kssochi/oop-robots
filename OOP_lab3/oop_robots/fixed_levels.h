#ifndef OOP_ROBOTS_FIXED_LEVELS_H_
#define OOP_ROBOTS_FIXED_LEVELS_H_

#include <string>
#include <istream>
#include "level.h"
#include "game_mode.h"

namespace robots {
class FixedLevels {
 public:
	explicit FixedLevels(const std::string& path = "levels.txt");
	explicit FixedLevels(std::istream& input);
	static constexpr int kMode = static_cast<int>(GameMode::kFixed);
	const std::string& definition() const { return definition_; }
	int LevelDifficulty(int number, int difficulty) const;
	int Count() const { return count_; }
	Level Create(int number, int difficulty) const;
 private:
	static constexpr int kMaxFixedLevels = 100;
	void ReadDefinition(std::istream& input);
	std::string definition_;
	int count_ = 0;
};
}
#endif
