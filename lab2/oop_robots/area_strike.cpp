#include "area_strike.h"

#include <cstddef>
#include <limits>
#include <memory>

#include "level.h"
#include "overload_status.h"
#include "position.h"
#include "robot.h"

namespace robots {

void AreaStrike::Apply(Level& level, std::size_t user_index) const {
	const Position center = level.robots().at(user_index).position();
	for (std::size_t index = 0; index < level.robots().size(); ++index) {
		const Robot& robot = level.robots()[index];
		if (index != user_index && robot.IsAlive() &&
		    center.DistanceTo(robot.position()) <= radius_) {
			level.DamageRobot(user_index, index, kDamage);
			level.AddStatus(index, std::make_unique<OverloadStatus>());
		}
	}
}

bool AreaStrike::CanUpgrade() const {
	return radius_ < std::numeric_limits<int>::max();
}

void AreaStrike::Upgrade() {
	if (CanUpgrade()) {
		++radius_;
	}
}

}  
