#include "cell.h"

#include <memory>
#include <stdexcept>
#include <utility>

#include "burning_status.h"
#include "i_status.h"
#include "item_kind.h"
#include "item_pickup_status.h"
#include "overload_status.h"
#include "random_generator.h"
#include "robot.h"
#include "shield_status.h"
#include "slow_status.h"
#include "status_set.h"

namespace robots {

Cell::Cell(bool passable, int movement_cost) {
	passable_ = passable;
	set_movement_cost(movement_cost);
}

bool Cell::IsPassable() const { return passable_; }

void Cell::set_passable(bool value) {
	passable_ = value;
	if (!value) {
		statuses_.clear();
	}
}

int Cell::movement_cost() const { return movement_cost_; }

void Cell::set_movement_cost(int value) {
	if (value < kNormalMovementCost || value > kMaxMovementCost) {
		throw std::invalid_argument("Invalid movement cost");
	}

	movement_cost_ = value;
}

void Cell::AddStatus(StatusKind kind) {
	if (!passable_ || kind < StatusKind::kSlow || kind >= StatusKind::kCount ||
	    statuses_.size() >= kMaxStatuses) {
		throw std::invalid_argument("Invalid cell status");
	}
	statuses_.push_back(kind);
}

void Cell::ApplyStatuses(Robot& robot, RandomGenerator& random) {
	if (statuses_.empty()) {
		return;
	}

	for (StatusKind kind : statuses_) {
		ApplyStatus(kind, robot, random);
	}
	const int consumed = random.GetInt(0, static_cast<int>(statuses_.size()) - 1);
	statuses_.erase(statuses_.begin() + consumed);
}

void Cell::ApplyStatus(StatusKind kind, Robot& robot,
                       RandomGenerator& random) const {
	std::unique_ptr<IStatus> status;
	switch (kind) {
		case StatusKind::kSlow:
			status = std::make_unique<SlowStatus>();
			break;
		case StatusKind::kOverload:
			status = std::make_unique<OverloadStatus>();
			break;
		case StatusKind::kBurning:
			status = std::make_unique<BurningStatus>(BurningStatus::kDefaultDuration);
			break;
		case StatusKind::kShield:
			status = std::make_unique<ShieldStatus>(kShieldStrength);
			break;
		case StatusKind::kItem: {
			if (!robot.inventory()) {
				return;
			}
			const auto item = static_cast<ItemKind>(
			    random.GetInt(0, static_cast<int>(ItemKind::kCount) - 1));
			status = std::make_unique<ItemPickupStatus>(item);
			break;
		}
		case StatusKind::kCount:
			return;
	}
	robot.statuses().Add(std::move(status), robot);
}

}  
