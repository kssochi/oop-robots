#include "cell.h"

#include <memory>
#include <stdexcept>
#include <utility>

#include "random_generator.h"
#include "robot.h"
#include "status_factory.h"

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
	if (kind == StatusKind::kItem && !robot.inventory()) { return; }
	robot.statuses().Add(StatusFactory().Create(kind, random), robot);
}

}
