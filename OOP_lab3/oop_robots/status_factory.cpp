#include "status_factory.h"

#include <stdexcept>
#include "burning_status.h"
#include "item_pickup_status.h"
#include "overload_status.h"
#include "random_generator.h"
#include "shield_status.h"
#include "slow_status.h"

namespace robots {

std::unique_ptr<IStatus> StatusFactory::Create(StatusKind kind, RandomGenerator& random) const {
	switch (kind) {
		case StatusKind::kSlow:
			return std::make_unique<SlowStatus>();
		case StatusKind::kOverload:
			return std::make_unique<OverloadStatus>();
		case StatusKind::kBurning:
			return std::make_unique<BurningStatus>(BurningStatus::kDefaultDuration);
		case StatusKind::kShield:
			return std::make_unique<ShieldStatus>(ShieldStatus::kDefaultStrength);
		case StatusKind::kItem: {
			const auto item = static_cast<ItemKind>(
			    random.GetInt(0, static_cast<int>(ItemKind::kCount) - 1));
			return std::make_unique<ItemPickupStatus>(item);
		}
		case StatusKind::kCount:
			break;
	}
	throw std::invalid_argument("Invalid status type");
}

}
