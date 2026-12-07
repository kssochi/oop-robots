#include "status_set.h"

#include <algorithm>
#include <memory>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace robots {

void StatusSet::Add(std::unique_ptr<IStatus> status, Robot& robot) {
	if (!status) {
		throw std::invalid_argument("Missing robot status");
	}
	RemoveExpired();
	status->OnApply(robot);
	if (status->IsExpired()) {
		return;
	}

	for (auto& current : statuses_) {
		if (current->kind() == status->kind()) {
			current->Merge(*status);
			return;
		}
	}
	statuses_.push_back(std::move(status));
}

bool StatusSet::BlocksMovement() const {
	return std::any_of(
	    statuses_.begin(), statuses_.end(),
	    [](const auto& status) { return status->BlocksMovement(); });
}

bool StatusSet::ConsumeAbilityBlock() {
	for (auto& status : statuses_) {
		if (status->ConsumeAbilityBlock()) {
			return true;
		}
	}
	return false;
}

int StatusSet::AbsorbDamage(int damage) {
	for (auto& status : statuses_) {
		damage = status->AbsorbDamage(damage);
	}
	return damage;
}

bool StatusSet::EndTurn(Robot& robot) {
	bool player_team_kill = false;
	for (auto& status : statuses_) {
		player_team_kill = status->EndTurn(robot) || player_team_kill;
	}
	RemoveExpired();
	return player_team_kill;
}

std::vector<std::string_view> StatusSet::Names() const {
	std::vector<std::string_view> names;
	for (const auto& status : statuses_) {
		if (!status->IsExpired()) {
			names.push_back(status->name());
		}
	}
	return names;
}

std::vector<const IStatus*> StatusSet::ActiveStatuses() const {
	std::vector<const IStatus*> result;
	for (const auto& status : statuses_) {
		if (!status->IsExpired()) { result.push_back(status.get()); }
	}
	return result;
}

void StatusSet::RemoveExpired() {
	statuses_.erase(
	    std::remove_if(statuses_.begin(), statuses_.end(),
			               [](const auto& status) { return status->IsExpired(); }),
	    statuses_.end());
}

}
