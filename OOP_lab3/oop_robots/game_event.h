#ifndef OOP_ROBOTS_GAME_EVENT_H_
#define OOP_ROBOTS_GAME_EVENT_H_

#include <optional>
#include "ability_kind.h"
#include "position.h"

namespace robots {

struct GameEvent {
	enum class Kind { kMove, kInteraction, kAbility, kRank, kSpawn };
	Kind kind;
	int actor_id = 0;
	int target_id = 0;
	std::optional<Position> position = std::nullopt;
	std::optional<AbilityKind> ability = std::nullopt;
	int previous_health = 0;
	int current_health = 0;
	int rank = 0;
};

}
#endif
