#include "untargeted_ability.h"

#include "level.h"
#include "robot.h"

namespace robots {

bool UntargetedAbility::CanApply(const Level& level, std::size_t user_index) const {
	return level.robots().at(user_index).IsAlive();
}

}  
