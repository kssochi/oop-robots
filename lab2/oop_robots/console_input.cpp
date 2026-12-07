#include "console_input.h"

#include <cctype>
#include <cstddef>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#include "ability_kind.h"
#include "i_ability.h"
#include "item_kind.h"
#include "position.h"

namespace robots {

char ConsoleInput::ReadCommand() const {
	std::string line;
	if (!std::getline(std::cin, line)) {
		return 'Q';
	}
	const auto first = line.find_first_not_of(" \t");
	if (first == std::string::npos) {
		return '\0';
	}
	return static_cast<char>(
	    std::toupper(static_cast<unsigned char>(line[first])));
}

std::optional<Position> ConsoleInput::Direction(char command) const {
	switch (command) {
		case 'W':
			return Position{0, -1};
		case 'A':
			return Position{-1, 0};
		case 'S':
			return Position{0, 1};
		case 'D':
			return Position{1, 0};
		default:
			return std::nullopt;
	}
}

std::optional<int> ConsoleInput::ReadNumber(int minimum, int maximum) const {
	std::string line;
	while (std::getline(std::cin, line)) {
		std::istringstream input(line);
		int value;
		char extra;
		if (input >> value && !(input >> extra) && value >= minimum &&
		    value <= maximum) {
			return value;
		}
		std::cout << "Enter a number from " << minimum << " to " << maximum << ": ";
	}
	return std::nullopt;
}

std::optional<AbilityKind> ConsoleInput::ChooseAbility(const AbilityBook& book,
                                                       AbilityMenu menu) const {
	const bool can_cancel = menu == AbilityMenu::kUse;
	const int ability_count = static_cast<int>(AbilityKind::kCount);
	switch (menu) {
		case AbilityMenu::kStart:
			std::cout << "\nChoose your starting ability:\n";
			break;
		case AbilityMenu::kUse:
			std::cout << "\nUse an ability:\n";
			break;
		case AbilityMenu::kRank:
			std::cout << "\nNew rank! Choose a new ability or upgrade one:\n";
			break;
	}

	while (true) {
		for (int index = 0; index < ability_count; ++index) {
			const auto kind = static_cast<AbilityKind>(index);
			const IAbility* ability = book.Find(kind);
			std::cout << index + 1 << ". " << book.Name(kind);
			if (menu == AbilityMenu::kUse) {
				if (ability) {
					std::cout << " (" << ability->energy_cost() << " energy)";
				} else {
					std::cout << " (not learned)";
				}
			}
			if (menu == AbilityMenu::kRank) {
				if (ability == nullptr) {
					std::cout << " (learn)";
				} else {
					std::cout << (ability->CanUpgrade() ? " (upgrade)" : " (max level)");
				}
			}
			std::cout << '\n';
		}
		if (can_cancel) {
			std::cout << "0. Cancel\n";
		}
		std::cout << "> ";
		const auto number = ReadNumber(can_cancel ? 0 : 1, ability_count);
		if (!number || *number == 0) {
			return std::nullopt;
		}

		const auto kind = static_cast<AbilityKind>(*number - 1);
		const IAbility* ability = book.Find(kind);
		bool available = ability == nullptr;
		if (menu == AbilityMenu::kUse) {
			available = ability != nullptr;
		} else if (menu == AbilityMenu::kRank && ability != nullptr) {
			available = ability->CanUpgrade();
		}
		if (available) {
			return kind;
		}
		std::cout << "This option is unavailable.\n";
	}
}

std::optional<ItemKind> ConsoleInput::ChooseItem(
    const Inventory& inventory) const {
	const int item_count = static_cast<int>(ItemKind::kCount);
	std::cout << "\nInventory:\n";
	for (int index = 0; index < item_count; ++index) {
		const auto kind = static_cast<ItemKind>(index);
		std::cout << index + 1 << ". " << inventory.Name(kind) << " x"
		          << inventory.Count(kind) << '\n';
	}
	std::cout << "0. Cancel\n> ";
	const auto number = ReadNumber(0, item_count);
	if (!number || *number == 0) {
		return std::nullopt;
	}
	return static_cast<ItemKind>(*number - 1);
}

std::optional<Position> ConsoleInput::ReadTarget() const {
	std::string line;
	std::cout << "Target X Y, or press Enter to cancel: ";
	while (std::getline(std::cin, line)) {
		if (line.find_first_not_of(" \t") == std::string::npos) {
			return std::nullopt;
		}
		std::istringstream input(line);
		Position target;
		char extra;
		if (input >> target.x >> target.y && !(input >> extra)) {
			return target;
		}
		std::cout << "Enter two coordinates, for example 3 4: ";
	}
	return std::nullopt;
}

bool ConsoleInput::IsClosed() const { return !std::cin; }

} 
