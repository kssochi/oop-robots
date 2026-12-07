#include "ranged_strike.h"

#include <cstddef>
#include <limits>
#include <memory>

#include "burning_status.h"
#include "game_field.h"
#include "level.h"
#include "position.h"
#include "robot.h"

namespace robots {

bool RangedStrike::CanApply(const Level& level, std::size_t user_index) const {
	if (!HasTarget()) {
		return false;
	}
	const Position target_cell = this->target_cell();
	const Position origin = level.robots().at(user_index).position();
	return !(origin == target_cell) &&
	       origin.DistanceTo(target_cell) <= kRadius &&
	       level.FindRobotAt(target_cell) >= 0 &&
	       level.field().HasClearShot(origin, target_cell);
}

void RangedStrike::Apply(Level& level, std::size_t user_index) const {
	const Position target_cell = this->target_cell();
	const auto index = static_cast<std::size_t>(level.FindRobotAt(target_cell));
	level.DamageRobot(user_index, index, damage_);

	const Robot& target = level.robots()[index];
	if (target.IsAlive()) {
		const bool player_team = !level.robots()[user_index].IsEnemy();
		level.AddStatus(index, std::make_unique<BurningStatus>(
		                           BurningStatus::kDefaultDuration, player_team));
	}
}

bool RangedStrike::CanUpgrade() const {
	return damage_ <= std::numeric_limits<int>::max() - kDamagePerUpgrade;
}

void RangedStrike::Upgrade() {
	if (CanUpgrade()) {
		damage_ += kDamagePerUpgrade;
	}
}

}  
