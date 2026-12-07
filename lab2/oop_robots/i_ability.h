#ifndef OOP_ROBOTS_I_ABILITY_H_
#define OOP_ROBOTS_I_ABILITY_H_

#include <cstddef>

#include "ability_kind.h"

namespace robots {

class Level;

class IAbility {
 public:
	virtual ~IAbility() = 0;
	virtual int energy_cost() const = 0;
	virtual AbilityTarget target() const = 0;
	virtual bool CanApply(const Level& level, std::size_t user_index) const = 0;
	virtual void Apply(Level& level, std::size_t user_index) const = 0;
	virtual bool CanUpgrade() const = 0;
	virtual void Upgrade() = 0;
};

inline IAbility::~IAbility() = default;

}  

#endif  