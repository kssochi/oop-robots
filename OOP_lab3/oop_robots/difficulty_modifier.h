#ifndef OOP_ROBOTS_DIFFICULTY_MODIFIER_H_
#define OOP_ROBOTS_DIFFICULTY_MODIFIER_H_
namespace robots {
inline constexpr int kMinDifficulty = 1;
inline constexpr int kMaxDifficulty = 3;
enum DifficultyModifier : unsigned {
	kSingleAbility = 1U,
	kRandomStatus = 2U,
	kKeepStatuses = 4U,
	kNoUpgrades = 8U
};
inline constexpr unsigned kAllDifficultyModifiers =
    kSingleAbility | kRandomStatus | kKeepStatuses | kNoUpgrades;
}
#endif
