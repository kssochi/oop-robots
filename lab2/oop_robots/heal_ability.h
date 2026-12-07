#ifndef OOP_ROBOTS_HEAL_ABILITY_H_
#define OOP_ROBOTS_HEAL_ABILITY_H_

#include "untargeted_ability.h"

namespace robots {

class HealAbility final : public UntargetedAbility {
 public:
	static constexpr int kInitialAmount = 20;

	int energy_cost() const override { return kEnergyCost; }
	void Apply(Level& level, std::size_t user_index) const override;
	bool CanUpgrade() const override;
	void Upgrade() override;

 private:
	static constexpr int kEnergyCost = 15;
	static constexpr int kHealingPerUpgrade = 5;
	int amount_ = kInitialAmount;
};

}  

#endif 
