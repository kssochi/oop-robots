#include "teleport_ability.h"

#include <cstddef>

#include "level.h"
#include "position.h"
#include "robot.h"

namespace robots {

bool TeleportAbility::CanApply(const Level& level, std::size_t user_index) const {
	if (!HasTarget()) {
		return false;
	}
	const Position target_cell = this->target_cell();
	return level.robots().at(user_index).position().DistanceTo(target_cell) <=
	           kRadius &&
	       level.IsFree(target_cell);
}

void TeleportAbility::Apply(Level& level, std::size_t user_index) const {
	const Position target_cell = this->target_cell();
	level.EnterCell(user_index, target_cell);
}

bool TeleportAbility::CanUpgrade() const {
	return energy_cost_ > kMinimumEnergyCost;
}

void TeleportAbility::Upgrade() {
	if (CanUpgrade()) {
		energy_cost_ -= kEnergyPerUpgrade;
	}
}

}  
