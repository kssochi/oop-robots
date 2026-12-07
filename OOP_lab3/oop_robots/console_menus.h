#ifndef OOP_ROBOTS_CONSOLE_MENUS_H_
#define OOP_ROBOTS_CONSOLE_MENUS_H_
#include "console_input.h"
#include "console_renderer.h"
namespace robots {
template<class Renderer>
class ConsoleMenus {
 public:
	ConsoleMenus(ConsoleInput& input, Renderer& renderer) : input_(input), renderer_(renderer) {}
	std::optional<int> ChooseNumber(int minimum, int maximum) {
		while (!input_.IsClosed()) {
			const auto value = input_.ReadNumber(minimum, maximum);
			if (value) { return value; }
			if (!input_.IsClosed()) {
				renderer_.Message("Enter a number from " + std::to_string(minimum) +
				                  " to " + std::to_string(maximum));
			}
		}
		return std::nullopt;
	}
	std::optional<AbilityKind> ChooseAbility(const AbilityBook& book,
	    ConsoleRenderer::AbilityMenu menu, bool allow_upgrade = true) {
		const bool can_cancel = menu == ConsoleRenderer::AbilityMenu::kUse;
		while (!input_.IsClosed()) {
			renderer_.ShowAbilities(book, menu, allow_upgrade);
			const auto number = ChooseNumber(can_cancel ? 0 : 1, static_cast<int>(AbilityKind::kCount));
			if (!number || *number == 0) { return std::nullopt; }
			const auto kind = static_cast<AbilityKind>(*number - 1);
			const auto* ability = book.Find(kind);
			bool available = !ability;
			if (can_cancel) { available = ability != nullptr; }
			else if (menu == ConsoleRenderer::AbilityMenu::kRank && ability) {
				available = allow_upgrade && ability->CanUpgrade();
			}
			if (available) { return kind; }
			renderer_.Message("This option is unavailable.");
		}
		return std::nullopt;
	}
	std::optional<ItemKind> ChooseItem(const Inventory& inventory) {
		renderer_.ShowInventory(inventory);
		const auto number = ChooseNumber(0, static_cast<int>(ItemKind::kCount));
		if (!number || *number == 0) { return std::nullopt; }
		return static_cast<ItemKind>(*number - 1);
	}
 private:
	ConsoleInput& input_;
	Renderer& renderer_;
};
}
#endif
