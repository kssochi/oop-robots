#include "console_renderer.h"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string_view>

#include "cell.h"
#include "game_field.h"
#include "level.h"
#include "robot.h"

namespace robots {

void ConsoleRenderer::CycleMode() {
	const int next =
	    (static_cast<int>(mode_) + 1) % static_cast<int>(Mode::kCount);
	mode_ = static_cast<Mode>(next);
}

const char* ConsoleRenderer::ModeName() const {
	switch (mode_) {
		case Mode::kEnemies:
			return "Enemies";
		case Mode::kWalls:
			return "Walls";
		case Mode::kStatuses:
			return "Status cells";
		default:
			return "Standard";
	}
}

char ConsoleRenderer::CellSymbol(const Level& level, int x, int y,
                                 int robot_index) const {
	if (robot_index >= 0) {
		const Robot& robot = level.robots()[robot_index];
		if (robot.IsPlayer()) {
			return 'P';
		}
		return robot.IsEnemy() ? 'E' : 'T';
	}
	if (level.factory().OccupiesCell(x, y)) {
		return 'F';
	}
	if (!level.field().IsPassable({x, y})) {
		return '#';
	}

	const int cost = level.field().movement_cost(x, y);
	return cost == Cell::kNormalMovementCost ? '.'
	                                         : static_cast<char>('0' + cost);
}

const char* ConsoleRenderer::CellColor(const Level& level, int x, int y,
                                       int robot_index) const {
	if (mode_ == Mode::kEnemies && robot_index >= 0 &&
	    level.robots()[robot_index].IsEnemy()) {
		return "\x1b[1;31m";
	}
	if (mode_ == Mode::kWalls && !level.field().IsPassable({x, y})) {
		return "\x1b[1;33m";
	}
	if (mode_ == Mode::kStatuses &&
	    !level.field().cell_at(x, y).statuses().empty()) {
		return "\x1b[1;36m";
	}
	return nullptr;
}

void ConsoleRenderer::Render(const Level& level, int turn_number) const {
	constexpr int kColumnWidth = 3;
	constexpr int kRowLabelWidth = 4;
	const GameField& field = level.field();
	std::cout << "\n--- Turn " << turn_number << " | View: " << ModeName()
	          << " ---\n";
	std::cout << " y\\x";
	for (int x = 0; x < field.width(); ++x) {
		std::cout << std::setw(kColumnWidth) << x;
	}
	std::cout << '\n';

	for (int y = 0; y < field.height(); ++y) {
		std::cout << std::setw(kRowLabelWidth) << y;
		for (int x = 0; x < field.width(); ++x) {
			const int robot_index = level.FindRobotAt({x, y});
			const char symbol = CellSymbol(level, x, y, robot_index);
			if (const char* color = CellColor(level, x, y, robot_index)) {
				std::cout << "  " << color << symbol << "\x1b[0m";
			} else {
				std::cout << "  " << symbol;
			}
		}
		std::cout << '\n';
	}

	std::cout << "P Player | T Teammate | E Enemy | F Factory | # Wall | . 2 3 "
	             "Movement cost\n";
	RenderPlayer(level);
}

void ConsoleRenderer::RenderPlayer(const Level& level) const {
	const Robot& player = level.player();
	std::cout << "HP " << player.health() << '/' << player.max_health()
	          << " | Energy " << player.energy() << '/' << player.max_energy()
	          << " | Attack " << player.attack() << " | Speed " << player.speed()
	          << " | Rank " << player.rank() << " | XP " << player.experience()
	          << '/' << player.experience_to_next_rank() << " | Enemies "
	          << level.CountEnemies() << '\n';
	const auto statuses = player.statuses().Names();
	if (!statuses.empty()) {
		std::cout << "Statuses:";
		for (std::string_view name : statuses) {
			std::cout << ' ' << name;
		}
		std::cout << '\n';
	}
}

void ConsoleRenderer::ShowInteraction(const Level& level,
                                      std::size_t actor_index, int target_index,
                                      int previous_health) const {
	const Robot& actor = level.robots()[actor_index];
	const Robot& target = level.robots()[target_index];
	if (actor.IsOnSameTeam(target)) {
		std::cout << "Robot " << actor_index << " healed robot " << target_index
		          << " for " << target.health() - previous_health << " HP.\n";
	} else {
		std::cout << "Robot " << actor_index << " attacked robot " << target_index
		          << " for " << previous_health - target.health() << " HP.\n";
	}
	if (!target.IsAlive()) {
		std::cout << "Robot " << target_index << " destroyed.\n";
	}
}

} 
