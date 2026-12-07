#include "inventory.h"

#include <array>
#include <cstddef>
#include <limits>
#include <stdexcept>
#include <algorithm>
#include <string_view>

#include "item_kind.h"
#include "robot.h"

namespace robots {

Inventory::Inventory(std::array<int, static_cast<std::size_t>(ItemKind::kCount)> counts, int boost_turns)
    : counts_(counts), boost_turns_(boost_turns) {
	if (boost_turns < 0 || boost_turns > kAttackDuration ||
	    std::any_of(counts.begin(), counts.end(), [](int count) { return count < 0; })) {
		throw std::invalid_argument("Invalid inventory state");
	}
}

int Inventory::Count(ItemKind item) const {
	return counts_.at(static_cast<std::size_t>(item));
}

std::string_view Inventory::Name(ItemKind item) const {
	constexpr std::array<std::string_view,
	                     static_cast<std::size_t>(ItemKind::kCount)>
	    kNames{"Medkit", "Battery", "Attack booster"};
	return kNames.at(static_cast<std::size_t>(item));
}

void Inventory::Add(ItemKind item) {
	int& count = counts_.at(static_cast<std::size_t>(item));
	if (count < std::numeric_limits<int>::max()) {
		++count;
	}
}

bool Inventory::Use(ItemKind item, Robot& robot) {
	int& count = counts_.at(static_cast<std::size_t>(item));
	if (count == 0 || !robot.IsAlive()) {
		return false;
	}

	switch (item) {
		case ItemKind::kHealth:
			robot.Heal(kHealthAmount);
			break;
		case ItemKind::kEnergy:
			robot.RestoreEnergy(kEnergyAmount);
			break;
		case ItemKind::kAttack:
			boost_turns_ = kAttackDuration;
			break;
		case ItemKind::kCount:
			return false;
	}
	--count;
	return true;
}

int Inventory::AttackBonus() const {
	return boost_turns_ > 0 ? kAttackAmount : 0;
}

void Inventory::EndTurn() {
	if (boost_turns_ > 0) {
		--boost_turns_;
	}
}

}
