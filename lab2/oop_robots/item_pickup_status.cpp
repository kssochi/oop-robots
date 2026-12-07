#include "item_pickup_status.h"

#include "robot.h"

namespace robots {

void ItemPickupStatus::OnApply(Robot& robot) {
	if (auto* inventory = robot.inventory()) {
		inventory->Add(item_);
	}
}

} 
