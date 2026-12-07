#ifndef OOP_ROBOTS_ABILITY_BOOK_H_
#define OOP_ROBOTS_ABILITY_BOOK_H_

#include <array>
#include <cstddef>
#include <memory>
#include <string_view>

#include "ability_kind.h"
#include "i_ability.h"

namespace robots {

class AbilityBook {
 public:
	std::string_view Name(AbilityKind kind) const;
	IAbility* Find(AbilityKind kind);
	const IAbility* Find(AbilityKind kind) const;
	bool Learn(AbilityKind kind);
	bool Upgrade(AbilityKind kind);
	int UpgradeCount(AbilityKind kind) const { return upgrades_.at(static_cast<std::size_t>(kind)); }

 private:
	std::array<std::unique_ptr<IAbility>,
	           static_cast<std::size_t>(AbilityKind::kCount)>
	    abilities_;
	std::array<int, static_cast<std::size_t>(AbilityKind::kCount)> upgrades_{};
};

}

#endif
