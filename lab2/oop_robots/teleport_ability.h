#ifndef OOP_ROBOTS_TELEPORT_ABILITY_H_
#define OOP_ROBOTS_TELEPORT_ABILITY_H_

#include "targeted_ability.h"

namespace robots {

class TeleportAbility final : public TargetedAbility {
 public:
	static constexpr int kRadius = 5;

	int energy_cost() const override { return energy_cost_; }
	AbilityTarget target() const override { return AbilityTarget::kCell; }
	bool CanApply(const Level& level, std::size_t user_index) const override;
	void Apply(Level& level, std::size_t user_index) const override;
	bool CanUpgrade() const override;
	void Upgrade() override;

 private:
	static constexpr int kEnergyPerUpgrade = 5;
	static constexpr int kMinimumEnergyCost = 5;
	static constexpr int kInitialEnergyCost = 20;
	int energy_cost_ = kInitialEnergyCost;
};

}  

#endif  
