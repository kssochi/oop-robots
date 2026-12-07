#ifndef OOP_ROBOTS_RANGED_STRIKE_H_
#define OOP_ROBOTS_RANGED_STRIKE_H_

#include "targeted_ability.h"

namespace robots {

class RangedStrike final : public TargetedAbility {
 public:
	int energy_cost() const override { return kEnergyCost; }
	AbilityTarget target() const override { return AbilityTarget::kRobot; }
	bool CanApply(const Level& level, std::size_t user_index) const override;
	void Apply(Level& level, std::size_t user_index) const override;
	bool CanUpgrade() const override;
	void Upgrade() override;

 private:
	static constexpr int kEnergyCost = 20;
	static constexpr int kRadius = 3;
	static constexpr int kDamagePerUpgrade = 5;
	static constexpr int kInitialDamage = 25;
	int damage_ = kInitialDamage;
};

}  

#endif 