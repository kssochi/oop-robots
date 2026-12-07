#include "burning_status.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include "robot.h"

namespace robots {

BurningStatus::BurningStatus(int turns, bool caused_by_player_team)
    : turns_left_(turns), caused_by_player_team_(caused_by_player_team) {
	if (turns <= 0) {
		throw std::invalid_argument("Burning duration must be positive");
	}
}

void BurningStatus::Merge(const IStatus& other) {
	const auto* burning = dynamic_cast<const BurningStatus*>(&other);
	if (burning) {
		turns_left_ += std::min(burning->turns_left_,
		                        std::numeric_limits<int>::max() - turns_left_);
		caused_by_player_team_ =
		    caused_by_player_team_ || burning->caused_by_player_team_;
	}
}

bool BurningStatus::EndTurn(Robot& robot) {
	if (IsExpired() || !robot.IsAlive()) {
		return false;
	}
	--turns_left_;
	robot.TakeDamage(kDamagePerTurn);
	return caused_by_player_team_ && !robot.IsAlive();
}

}  
