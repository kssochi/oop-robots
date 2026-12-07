#ifndef OOP_ROBOTS_TARGETED_ABILITY_H_
#define OOP_ROBOTS_TARGETED_ABILITY_H_

#include <optional>

#include "i_ability.h"
#include "position.h"

namespace robots {

class TargetedAbility : public IAbility {
 public:
	void SetTarget(Position target_cell) { target_cell_ = target_cell; }

 protected:
	bool HasTarget() const { return target_cell_.has_value(); }
	Position target_cell() const { return target_cell_.value(); }

 private:
	std::optional<Position> target_cell_;
};

}

#endif
