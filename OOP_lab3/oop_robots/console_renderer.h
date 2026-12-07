#ifndef OOP_ROBOTS_CONSOLE_RENDERER_H_
#define OOP_ROBOTS_CONSOLE_RENDERER_H_

#include <cstddef>
#include <array>
#include <string>
#include "level.h"

namespace robots {

class Level;
class AbilityBook;
class Inventory;

class ConsoleRenderer {
 public:
	ConsoleRenderer();
	enum class AbilityMenu { kStart, kUse, kRank };
	void ShowAbilities(const AbilityBook& book, AbilityMenu menu, bool allow_upgrade) const;
	void ShowInventory(const Inventory& inventory) const;
	void Render(const Level& level, int turn_number) const;
	void ShowInteraction(const Level::MoveOutcome& outcome) const;
	void CycleMode();
	bool LoadStyle(const std::string& path);
	void Message(const std::string& text) const;

 private:
	enum class Mode { kStandard, kEnemies, kWalls, kStatuses, kCount };
	enum class Tile {
		kPlayer, kEnemy, kTeammate, kFactory, kWall,
		kNormal, kRough, kHeavy, kStatusNormal, kStatusRough, kStatusHeavy, kCount
	};
	static constexpr std::size_t kModeCount = static_cast<std::size_t>(Mode::kCount);
	static constexpr std::size_t kTileCount = static_cast<std::size_t>(Tile::kCount);

	const char* ModeName() const;
	Tile TileFor(const Level& level, int x, int y, int robot_index) const;
	char CellSymbol(Tile tile) const;
	const char* CellColor(Tile tile, bool has_status) const;
	void RenderPlayer(const Level& level) const;

	Mode mode_ = Mode::kStandard;
	std::array<std::array<char, kTileCount>, kModeCount> symbols_{};
	std::array<std::array<std::string, kTileCount>, kModeCount> colors_{};
	bool custom_ = false;
};

}

#endif
