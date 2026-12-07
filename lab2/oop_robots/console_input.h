#ifndef OOP_ROBOTS_CONSOLE_INPUT_H_
#define OOP_ROBOTS_CONSOLE_INPUT_H_

#include <optional>

#include "ability_book.h"
#include "ability_kind.h"
#include "inventory.h"
#include "item_kind.h"
#include "position.h"

namespace robots {

class ConsoleInput {
 public:
	enum class AbilityMenu { kStart, kUse, kRank };

	char ReadCommand() const;
	std::optional<Position> Direction(char command) const;
	std::optional<AbilityKind> ChooseAbility(const AbilityBook& book,
	                                         AbilityMenu menu) const;
	std::optional<ItemKind> ChooseItem(const Inventory& inventory) const;
	std::optional<Position> ReadTarget() const;
	bool IsClosed() const;

 private:
	std::optional<int> ReadNumber(int minimum, int maximum) const;
};

} 

#endif 