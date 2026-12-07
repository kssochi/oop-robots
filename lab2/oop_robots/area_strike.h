#ifndef OOP_ROBOTS_AREA_STRIKE_H_
#define OOP_ROBOTS_AREA_STRIKE_H_

#include "untargeted_ability.h"

namespace robots {

class AreaStrike final : public UntargetedAbility {
 public:
	int energy_cost() const override { return kEnergyCost; }
	void Apply(Level& level, std::size_t user_index) const override;
	bool CanUpgrade() const override;
	void Upgrade() override;

 private:
	static constexpr int kEnergyCost = 15;
	static constexpr int kDamage = 15;
	static constexpr int kInitialRadius = 1;
	int radius_ = kInitialRadius;
};

}  

#endif 
