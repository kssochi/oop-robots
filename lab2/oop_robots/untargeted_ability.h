#ifndef OOP_ROBOTS_UNTARGETED_ABILITY_H_
#define OOP_ROBOTS_UNTARGETED_ABILITY_H_

#include <cstddef>

#include "i_ability.h"

namespace robots {

class UntargetedAbility : public IAbility {
 public:
	AbilityTarget target() const final { return AbilityTarget::kNone; }
	bool CanApply(const Level& level, std::size_t user_index) const final;
};

}  

#endif 
