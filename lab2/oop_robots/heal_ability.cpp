#include "heal_ability.h"

#include <cstddef>
#include <limits>
#include <memory>

#include "level.h"
#include "robot.h"
#include "shield_status.h"

namespace robots {

void HealAbility::Apply(Level& level, std::size_t user_index) const {
	const Robot& user = level.robots().at(user_index);
	const int missing_health = user.max_health() - user.health();
	level.HealRobot(user_index, amount_);
	if (amount_ > missing_health) {
		level.AddStatus(user_index,
		                std::make_unique<ShieldStatus>(amount_ - missing_health));
	}
}

bool HealAbility::CanUpgrade() const {
	return amount_ <= std::numeric_limits<int>::max() - kHealingPerUpgrade;
}

void HealAbility::Upgrade() {
	if (CanUpgrade()) {
		amount_ += kHealingPerUpgrade;
	}
}

}  
