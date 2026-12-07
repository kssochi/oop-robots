#ifndef OOP_ROBOTS_GAME_H_
#define OOP_ROBOTS_GAME_H_
#include <limits>
#include <stdexcept>
#include "level.h"
#include "difficulty_modifier.h"
#include "computer_player.h"
namespace robots {
template<class LevelStrategy>
class Game {
 public:
	Game(LevelStrategy strategy, int difficulty, unsigned modifiers)
	    : strategy_(std::move(strategy)), difficulty_(CheckDifficulty(difficulty)),
	      modifiers_(CheckModifiers(modifiers)), level_(strategy_.Create(1, difficulty_)) {
		movement_ = level_.player().speed();
		if (HasModifier(kRandomStatus)) { level_.ApplyRandomPlayerStatus(); }
	}
	const Level& level() const { return level_; }
	int number() const { return number_; }
	int turn() const { return turn_; }
	int movement() const { return movement_; }
	int difficulty() const { return difficulty_; }
	unsigned modifiers() const { return modifiers_; }
	int rewarded_rank() const { return rewarded_rank_; }
	bool ability_used() const { return ability_used_; }
	const LevelStrategy& strategy() const { return strategy_; }
	Game(LevelStrategy strategy, int difficulty, unsigned modifiers, Level level,
	     int number, int turn, int movement, int rewarded_rank, bool ability_used)
	    : strategy_(std::move(strategy)), difficulty_(CheckDifficulty(difficulty)),
	      modifiers_(CheckModifiers(modifiers)), level_(std::move(level)), number_(number),
	      turn_(turn), movement_(movement), rewarded_rank_(rewarded_rank), ability_used_(ability_used) {
		if (number < 1 || turn < 1 || (strategy_.Count() != 0 && number > strategy_.Count()) ||
		    movement < 0 || movement > level_.player().speed() || rewarded_rank < 1 ||
		    rewarded_rank > level_.player().rank()) {
			throw std::invalid_argument("Invalid restored game state");
		}
	}
	bool HasModifier(unsigned flag) const { return (modifiers_ & flag) != 0; }
	bool NeedsReward() const { return rewarded_rank_ < level_.player().rank(); }
	bool Reward(AbilityKind kind) {
		if (!NeedsReward() || Lost()) { return false; }
		const bool learned = level_.player().abilities().Find(kind) != nullptr;
		if (learned && HasModifier(kNoUpgrades)) { return false; }
		if (learned ? level_.UpgradePlayerAbility(kind) : level_.LearnPlayerAbility(kind)) {
			++rewarded_rank_;
			return true;
		}
		return false;
	}
	bool CanReward() const {
		const auto& book = level_.player().abilities();
		for (int i = 0; i < static_cast<int>(AbilityKind::kCount); ++i) {
			const auto* ability = book.Find(static_cast<AbilityKind>(i));
			if (!ability || (!HasModifier(kNoUpgrades) && ability->CanUpgrade())) { return true; }
		}
		return false;
	}
	void SkipUnavailableReward() { if (NeedsReward() && !CanReward()) { ++rewarded_rank_; } }
	std::vector<GameEvent> TakeEvents() { return level_.TakeEvents(); }
	bool Learn(AbilityKind kind) {
		if (Lost() || Cleared()) { return false; }
		for (int i = 0; i < static_cast<int>(AbilityKind::kCount); ++i) {
			if (level_.player().abilities().Find(static_cast<AbilityKind>(i))) { return false; }
		}
		return level_.LearnPlayerAbility(kind);
	}
	bool UseItem(ItemKind kind) { return !Lost() && !Cleared() && !NeedsReward() && level_.UsePlayerItem(kind); }
	Level::MoveOutcome Move(Position direction) {
		if (Lost() || Cleared() || NeedsReward()) {
			return {Level::MoveResult::kBlocked, -1, 0, Level::MoveBlock::kInactive};
		}
		auto result = level_.TryMove(0, direction, movement_);
		if (result.result == Level::MoveResult::kInteracted) { movement_ = 0; }
		level_.RemoveDestroyedRobots();
		return result;
	}
	Level::AbilityResult Ability(AbilityKind kind, std::optional<Position> target) {
		if (Lost() || Cleared() || NeedsReward()) { return Level::AbilityResult::kUnknown; }
		if (HasModifier(kSingleAbility) && ability_used_) { return Level::AbilityResult::kTurnLimit; }
		const auto result = level_.UseAbility(0, kind, target);
		if (result == Level::AbilityResult::kUsed) { ability_used_ = true; }
		level_.RemoveDestroyedRobots();
		return result;
	}
	bool Lost() const { return !level_.player().IsAlive(); }
	bool Cleared() const { return level_.CountEnemies() == 0; }
	bool Won() const { return Cleared() && strategy_.Count() != 0 && number_ == strategy_.Count() && !Lost(); }
	bool NextLevel() {
		if (!Cleared() || Lost() || NeedsReward() || Won() ||
		    number_ == std::numeric_limits<int>::max()) { return false; }
		Level next = strategy_.Create(number_ + 1, difficulty_);
		next.CarryPlayerFrom(level_, HasModifier(kKeepStatuses));
		level_ = std::move(next); ++number_; turn_ = 1; movement_ = level_.player().speed(); ability_used_ = false;
		if (HasModifier(kRandomStatus)) { level_.ApplyRandomPlayerStatus(); }
		return true;
	}
	void EndTurn() {
		if (Lost() || Cleared() || NeedsReward()) { return; }
		for (std::size_t index = 1; index < level_.robots().size() && !Lost() && !Cleared(); ++index) {
			computer_.TakeTurn(level_, index);
		}
		if (!Lost() && !Cleared()) { level_.FinishTurn(); }
		level_.RemoveDestroyedRobots();
		if (turn_ < std::numeric_limits<int>::max()) { ++turn_; }
		movement_ = level_.player().speed(); ability_used_ = false;
		if (HasModifier(kRandomStatus) && !Lost()) { level_.ApplyRandomPlayerStatus(); }
	}
 private:
	int CheckDifficulty(int difficulty) const {
		if (difficulty < kMinDifficulty || difficulty > kMaxDifficulty) {
			throw std::invalid_argument("Invalid difficulty");
		}
		return difficulty;
	}
	unsigned CheckModifiers(unsigned modifiers) const {
		if (modifiers & ~kAllDifficultyModifiers) { throw std::invalid_argument("Invalid modifiers"); }
		return modifiers;
	}
	LevelStrategy strategy_;
	int difficulty_;
	unsigned modifiers_;
	Level level_;
	ComputerPlayer computer_;
	int number_ = 1;
	int turn_ = 1;
	int movement_ = 0;
	int rewarded_rank_ = 1;
	bool ability_used_ = false;
};
}
#endif
