#ifndef OOP_ROBOTS_CONSOLE_RENDERER_H_
#define OOP_ROBOTS_CONSOLE_RENDERER_H_

#include <cstddef>

namespace robots {

class Level;

class ConsoleRenderer {
 public:
	void Render(const Level& level, int turn_number) const;
	void ShowInteraction(const Level& level, std::size_t actor_index,
	                     int target_index, int previous_health) const;
	void CycleMode();

 private:
	enum class Mode { kStandard, kEnemies, kWalls, kStatuses, kCount };

	const char* ModeName() const;
	char CellSymbol(const Level& level, int x, int y, int robot_index) const;
	const char* CellColor(const Level& level, int x, int y,
	                      int robot_index) const;
	void RenderPlayer(const Level& level) const;

	Mode mode_ = Mode::kStandard;
};

} 

#endif 