#include "game.h"

#include <cstddef>
#include <iostream>
#include <optional>

#include "ability_book.h"
#include "ability_kind.h"
#include "i_ability.h"
#include "inventory.h"
#include "position.h"
#include "robot.h"

namespace robots {

Game::Game(int width, int height) : level_(width, height) {}

bool Game::IsFinished() const {
	return !level_.player().IsAlive() || level_.CountEnemies() == 0;
}

void Game::ChooseStartingAbility() {
	const auto kind = input_.ChooseAbility(level_.player().abilities(),
	                                       ConsoleInput::AbilityMenu::kStart);
	if (kind) {
		level_.LearnPlayerAbility(*kind);
	} else {
		quit_requested_ = true;
	}
}

void Game::HandleRankUps() {
	while (rewarded_rank_ < level_.player().rank() && level_.player().IsAlive() &&
	       !quit_requested_) {
		const auto kind = input_.ChooseAbility(level_.player().abilities(),
		                                       ConsoleInput::AbilityMenu::kRank);
		if (!kind) {
			quit_requested_ = true;
			return;
		}
		if (level_.player().abilities().Find(*kind)) {
			level_.UpgradePlayerAbility(*kind);
		} else {
			level_.LearnPlayerAbility(*kind);
		}
		++rewarded_rank_;
	}
}

void Game::UsePlayerAbility() {
	const auto& book = level_.player().abilities();
	const auto kind = input_.ChooseAbility(book, ConsoleInput::AbilityMenu::kUse);
	if (!kind) {
		return;
	}

	std::optional<Position> target;
	if (book.Find(*kind)->target() != AbilityTarget::kNone) {
		const auto selected = input_.ReadTarget();
		if (!selected) {
			return;
		}
		target = *selected;
	}

	switch (level_.UseAbility(0, *kind, target)) {
		case Level::AbilityResult::kUsed:
			std::cout << book.Name(*kind) << " used.\n";
			break;
		case Level::AbilityResult::kOverloaded:
			std::cout << "Overload blocked the ability. Overload removed.\n";
			break;
		case Level::AbilityResult::kNoEnergy:
			std::cout << "Not enough energy.\n";
			break;
		case Level::AbilityResult::kInvalidTarget:
			std::cout
			    << "No valid target in range, or the path or cell is blocked.\n";
			break;
		case Level::AbilityResult::kUnknown:
			std::cout << "Ability unavailable.\n";
			break;
	}
}

void Game::UsePlayerItem() {
	const Inventory& inventory = *level_.player().inventory();
	const auto item = input_.ChooseItem(inventory);
	if (item) {
		if (level_.UsePlayerItem(*item)) {
			std::cout << inventory.Name(*item) << " used.\n";
		} else {
			std::cout << "You do not have this item.\n";
		}
	}
}

Level::MoveResult Game::MoveRobot(std::size_t index, Position direction,
                                  int& movement_points) {
	const Level::MoveOutcome outcome =
	    level_.TryMove(index, direction, movement_points);
	if (outcome.result == Level::MoveResult::kInteracted) {
		renderer_.ShowInteraction(level_, index, outcome.target_index,
		                          outcome.previous_health);
	}
	return outcome.result;
}

void Game::PlayPlayerTurn() {
	int movement_points = level_.player().speed();
	while (!IsFinished() && !quit_requested_) {
		renderer_.Render(level_, turn_number_);
		std::cout << "Movement points: " << movement_points;
		if (level_.player().statuses().BlocksMovement()) {
			std::cout << " (blocked by Slow)";
		}
		std::cout << "\nW/A/S/D move | C abilities | I inventory | V view | E end "
		             "turn | Q quit\n> ";

		const char command = input_.ReadCommand();
		if (command == 'Q' || command == 'E') {
			quit_requested_ = command == 'Q';
			return;
		}
		switch (command) {
			case 'C':
				UsePlayerAbility();
				break;
			case 'I':
				UsePlayerItem();
				break;
			case 'V':
				renderer_.CycleMode();
				break;
			default: {
				const auto direction = input_.Direction(command);
				if (!direction) {
					std::cout << "Unknown command.\n";
					break;
				}
				const auto result = MoveRobot(0, *direction, movement_points);
				if (result == Level::MoveResult::kBlocked) {
					std::cout << "Cannot move there this turn.\n";
				} else if (result == Level::MoveResult::kInteracted) {
					movement_points = 0;
				}
				break;
			}
		}
		quit_requested_ = input_.IsClosed();
		HandleRankUps();
	}
}

bool Game::MoveComputerRobot(std::size_t index, int& movement_points) {
	const Robot& robot = level_.robots()[index];
	const Position origin = robot.position();
	const Position player = level_.player().position();
	const auto directions = level_.ShuffledDirections();

	if (robot.IsEnemy()) {
		for (const auto direction : directions) {
			const Position next{origin.x + direction.x, origin.y + direction.y};
			if (next.WalkingDistanceTo(player) >= origin.WalkingDistanceTo(player)) {
				continue;
			}
			const auto result = MoveRobot(index, direction, movement_points);
			if (result != Level::MoveResult::kBlocked) {
				return result == Level::MoveResult::kMoved;
			}
		}
		if (computer_.TryTeleport(level_, index)) {
			std::cout << "Enemy " << index << " teleported.\n";
			return true;
		}
	}

	for (const auto direction : directions) {
		const auto result = MoveRobot(index, direction, movement_points);
		if (result != Level::MoveResult::kBlocked) {
			return result == Level::MoveResult::kMoved;
		}
	}
	return false;
}

void Game::PlayComputerTurns() {
	for (std::size_t index = 1; index < level_.robots().size() && !IsFinished();
	     ++index) {
		const Robot& robot = level_.robots()[index];
		if (!robot.IsAlive()) {
			continue;
		}

		computer_.HealIfNeeded(level_, index);
		int movement_points = robot.speed();
		while (movement_points > 0 && !IsFinished()) {
			if (!MoveComputerRobot(index, movement_points)) {
				break;
			}
		}
	}
}

void Game::Run() {
	ChooseStartingAbility();
	while (!IsFinished() && !quit_requested_) {
		PlayPlayerTurn();
		if (IsFinished() || quit_requested_) {
			break;
		}

		PlayComputerTurns();
		if (!IsFinished()) {
			level_.FinishTurn();
			++turn_number_;
		}
		HandleRankUps();
	}

	renderer_.Render(level_, turn_number_);
	if (quit_requested_ && !IsFinished()) {
		std::cout << "Game stopped.\n";
	} else {
		std::cout << (level_.player().IsAlive() ? "You won!\n" : "You lost.\n");
	}
}

}  
