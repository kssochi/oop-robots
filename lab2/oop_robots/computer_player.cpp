#include "computer_player.h"

#include <cstddef>

#include "ability_kind.h"
#include "heal_ability.h"
#include "level.h"
#include "position.h"
#include "robot.h"
#include "teleport_ability.h"

namespace robots {

void ComputerPlayer::HealIfNeeded(Level& level, std::size_t robot_index) const {
	const Robot& robot = level.robots().at(robot_index);
	if (!robot.abilities().Find(AbilityKind::kHeal)) {
		return;
	}
	while (robot.max_health() - robot.health() >= HealAbility::kInitialAmount) {
		if (level.UseAbility(robot_index, AbilityKind::kHeal) !=
		    Level::AbilityResult::kUsed) {
			break;
		}
	}
}

bool ComputerPlayer::TryTeleport(Level& level, std::size_t robot_index) const {
	const Robot& robot = level.robots().at(robot_index);
	if (!robot.abilities().Find(AbilityKind::kTeleport)) {
		return false;
	}

	const Position player = level.player().position();
	const Position origin = robot.position();
	Position best_cell = origin;
	long long best_distance = origin.WalkingDistanceTo(player);

	const int radius = TeleportAbility::kRadius;
	for (int dy = -radius; dy <= radius; ++dy) {
		for (int dx = -radius; dx <= radius; ++dx) {
			const Position candidate{origin.x + dx, origin.y + dy};
			const auto distance = candidate.WalkingDistanceTo(player);
			if (distance < best_distance && level.IsFree(candidate)) {
				best_cell = candidate;
				best_distance = distance;
			}
		}
	}
	return !(best_cell == origin) &&
	       level.UseAbility(robot_index, AbilityKind::kTeleport, best_cell) ==
	           Level::AbilityResult::kUsed;
}

}  
