#include "console_renderer.h"

#include <cstddef>
#include <iomanip>
#include <fstream>
#include <iostream>
#include <string_view>
#include <vector>

#include "ability_book.h"
#include "inventory.h"
#include "cell.h"
#include "game_field.h"
#include "level.h"
#include "robot.h"

namespace robots {

ConsoleRenderer::ConsoleRenderer() {
	constexpr std::array<char, kTileCount> kDefaultSymbols{
	    'P', 'E', 'T', 'F', '#', '.', '2', '3', '.', '2', '3'};
	symbols_.fill(kDefaultSymbols);
}

void ConsoleRenderer::ShowAbilities(const AbilityBook& book, AbilityMenu menu,
                                    bool allow_upgrade) const {
	if (menu == AbilityMenu::kStart) { Message("Choose your starting ability:"); }
	else if (menu == AbilityMenu::kUse) { Message("Use an ability:"); }
	else { Message("New rank! Choose a new ability or upgrade one:"); }
	for (int index = 0; index < static_cast<int>(AbilityKind::kCount); ++index) {
		const auto kind = static_cast<AbilityKind>(index);
		const IAbility* ability = book.Find(kind);
		std::cout << index + 1 << ". " << book.Name(kind);
		if (menu == AbilityMenu::kUse) {
			if (ability) { std::cout << " (" << ability->energy_cost() << " energy)"; }
			else { std::cout << " (not learned)"; }
		} else if (menu == AbilityMenu::kRank) {
			if (!ability) { std::cout << " (learn)"; }
			else if (!allow_upgrade) { std::cout << " (upgrades disabled)"; }
			else { std::cout << (ability->CanUpgrade() ? " (upgrade)" : " (max level)"); }
		}
		std::cout << '\n';
	}
	if (menu == AbilityMenu::kUse) { Message("0. Cancel"); }
}

void ConsoleRenderer::ShowInventory(const Inventory& inventory) const {
	Message("Inventory:");
	for (int index = 0; index < static_cast<int>(ItemKind::kCount); ++index) {
		const auto kind = static_cast<ItemKind>(index);
		std::cout << index + 1 << ". " << inventory.Name(kind) << " x"
		          << inventory.Count(kind) << '\n';
	}
	Message("0. Cancel");
}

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

ConsoleRenderer::Tile ConsoleRenderer::TileFor(const Level& level, int x, int y,
                                                int robot_index) const {
	if (robot_index >= 0) {
		const Robot& robot = level.robots()[robot_index];
		if (robot.IsPlayer()) { return Tile::kPlayer; }
		return robot.IsEnemy() ? Tile::kEnemy : Tile::kTeammate;
	}
	if (level.factory().OccupiesCell(x, y)) { return Tile::kFactory; }
	if (!level.field().IsPassable({x, y})) { return Tile::kWall; }
	constexpr std::array kTerrain{Tile::kNormal, Tile::kRough, Tile::kHeavy};
	constexpr std::array kStatusTerrain{Tile::kStatusNormal, Tile::kStatusRough,
	                                    Tile::kStatusHeavy};
	const Cell& cell = level.field().cell_at(x, y);
	const auto& tiles = cell.statuses().empty() ? kTerrain : kStatusTerrain;
	return tiles.at(cell.movement_cost() - Cell::kNormalMovementCost);
}

char ConsoleRenderer::CellSymbol(Tile tile) const {
	return symbols_[static_cast<std::size_t>(mode_)][static_cast<std::size_t>(tile)];
}

bool ConsoleRenderer::LoadStyle(const std::string& path) {
	constexpr int kDefaultColor = 0;
	constexpr int kFirstAnsiColor = 30;
	constexpr int kLastAnsiColor = 37;
	std::ifstream file(path);
	auto symbols = symbols_;
	auto colors = colors_;
	for (std::size_t mode = 0; mode < kModeCount; ++mode) {
		for (std::size_t tile = 0; tile < kTileCount; ++tile) {
			int color;
			if (!(file >> symbols[mode][tile] >> color) ||
			    (color != kDefaultColor && (color < kFirstAnsiColor || color > kLastAnsiColor))) {
				return false;
			}
			colors[mode][tile] = color == kDefaultColor ? "" :
			                     "\x1b[" + std::to_string(color) + "m";
		}
	}
	std::string extra;
	if (file >> extra) { return false; }
	symbols_ = symbols;
	colors_ = colors;
	custom_ = true;
	return true;
}

void ConsoleRenderer::Message(const std::string& text) const { std::cout << text << '\n'; }

const char* ConsoleRenderer::CellColor(Tile tile, bool has_status) const {
	if (custom_) {
		const auto& color = colors_[static_cast<std::size_t>(mode_)][static_cast<std::size_t>(tile)];
		return color.empty() ? nullptr : color.c_str();
	}
	if (mode_ == Mode::kEnemies && tile == Tile::kEnemy) {
		return "\x1b[1;31m";
	}
	if (mode_ == Mode::kWalls && (tile == Tile::kWall || tile == Tile::kFactory)) {
		return "\x1b[1;33m";
	}
	if (mode_ == Mode::kStatuses && has_status) {
		return "\x1b[1;36m";
	}
	return nullptr;
}

void ConsoleRenderer::Render(const Level& level, int turn_number) const {
	constexpr int kColumnWidth = 3;
	constexpr int kRowLabelWidth = 4;
	const GameField& field = level.field();
	std::vector<int> robot_indices(field.width() * field.height(), -1);
	for (std::size_t index = 0; index < level.robots().size(); ++index) {
		const Robot& robot = level.robots()[index];
		if (robot.IsAlive()) {
			robot_indices[robot.y() * field.width() + robot.x()] = static_cast<int>(index);
		}
	}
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
			const int robot_index = robot_indices[y * field.width() + x];
			const Tile tile = TileFor(level, x, y, robot_index);
			const char symbol = CellSymbol(tile);
			const bool has_status = !field.cell_at(x, y).statuses().empty();
			if (const char* color = CellColor(tile, has_status)) {
				std::cout << "  " << color << symbol << "\x1b[0m";
			} else {
				std::cout << "  " << symbol;
			}
		}
		std::cout << '\n';
	}

	std::cout << "Legend: ";
	const std::array<const char*, kTileCount> names{
	    "Player", "Enemy", "Teammate", "Factory", "Wall", "Cost 1", "Cost 2",
	    "Cost 3", "Status cost 1", "Status cost 2", "Status cost 3"};
	for (std::size_t i = 0; i < names.size(); ++i) {
		std::cout << symbols_[static_cast<int>(mode_)][i] << ' ' << names[i] << " | ";
	}
	std::cout << '\n';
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

void ConsoleRenderer::ShowInteraction(const Level::MoveOutcome& outcome) const {
	if (outcome.same_team) {
		std::cout << "Player healed robot " << outcome.target_id
		          << " for " << outcome.current_health - outcome.previous_health << " HP.\n";
	} else {
		std::cout << "Player attacked robot " << outcome.target_id
		          << " for " << outcome.previous_health - outcome.current_health << " HP.\n";
	}
	if (outcome.current_health == 0) {
		std::cout << "Robot " << outcome.target_id << " destroyed.\n";
	}
}

}
