#include "shield_status.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace robots {

ShieldStatus::ShieldStatus(int strength) : strength_(strength) {
	if (strength <= 0) {
		throw std::invalid_argument("Shield strength must be positive");
	}
}

void ShieldStatus::Merge(const IStatus& other) {
	const auto* shield = dynamic_cast<const ShieldStatus*>(&other);
	if (shield) {
		strength_ += std::min(shield->strength_,
		                      std::numeric_limits<int>::max() - strength_);
	}
}

int ShieldStatus::AbsorbDamage(int damage) {
	if (damage <= strength_) {
		return 0;
	}

	const int remaining_damage = damage - strength_;
	strength_ = 0;
	return remaining_damage;
}

}
