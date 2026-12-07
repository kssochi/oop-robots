#include "ability_book.h"

#include "area_strike.h"
#include "heal_ability.h"
#include "ranged_strike.h"
#include "teleport_ability.h"

namespace robots {

std::string_view AbilityBook::Name(AbilityKind kind) const {
	constexpr std::array<std::string_view,
	                     static_cast<std::size_t>(AbilityKind::kCount)>
	    kNames{"Area strike", "Ranged strike", "Heal", "Teleport"};
	return kNames.at(static_cast<std::size_t>(kind));
}

IAbility* AbilityBook::Find(AbilityKind kind) {
	return abilities_.at(static_cast<std::size_t>(kind)).get();
}

const IAbility* AbilityBook::Find(AbilityKind kind) const {
	return abilities_.at(static_cast<std::size_t>(kind)).get();
}

bool AbilityBook::Learn(AbilityKind kind) {
	auto& ability = abilities_.at(static_cast<std::size_t>(kind));
	if (ability) {
		return false;
	}

	switch (kind) {
		case AbilityKind::kAreaStrike:
			ability = std::make_unique<AreaStrike>();
			break;
		case AbilityKind::kRangedStrike:
			ability = std::make_unique<RangedStrike>();
			break;
		case AbilityKind::kHeal:
			ability = std::make_unique<HealAbility>();
			break;
		case AbilityKind::kTeleport:
			ability = std::make_unique<TeleportAbility>();
			break;
		case AbilityKind::kCount:
			return false;
	}
	return true;
}

bool AbilityBook::Upgrade(AbilityKind kind) {
	auto& ability = abilities_.at(static_cast<std::size_t>(kind));
	if (!ability || !ability->CanUpgrade()) {
		return false;
	}
	ability->Upgrade();
	++upgrades_.at(static_cast<std::size_t>(kind));
	return true;
}

}
