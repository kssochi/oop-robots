#ifndef OOP_ROBOTS_INVENTORY_H_
#define OOP_ROBOTS_INVENTORY_H_

#include <array>
#include <cstddef>
#include <string_view>

#include "item_kind.h"

namespace robots {

class Robot;

class Inventory {
 public:
	int Count(ItemKind item) const;
	Inventory() = default;
	Inventory(std::array<int, static_cast<std::size_t>(ItemKind::kCount)> counts, int boost_turns);
	int boost_turns() const { return boost_turns_; }
	std::string_view Name(ItemKind item) const;
	void Add(ItemKind item);
	bool Use(ItemKind item, Robot& robot);
	int AttackBonus() const;
	void EndTurn();

 private:
	static constexpr int kHealthAmount = 25;
	static constexpr int kEnergyAmount = 20;
	static constexpr int kAttackAmount = 5;
	static constexpr int kAttackDuration = 2;

	std::array<int, static_cast<std::size_t>(ItemKind::kCount)> counts_{};
	int boost_turns_ = 0;
};

}

#endif
