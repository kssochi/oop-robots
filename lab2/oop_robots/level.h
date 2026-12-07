#ifndef OOP_ROBOTS_LEVEL_H_
#define OOP_ROBOTS_LEVEL_H_

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

#include "ability_kind.h"
#include "game_field.h"
#include "i_status.h"
#include "item_kind.h"
#include "position.h"
#include "random_generator.h"
#include "robot.h"
#include "robot_factory.h"

namespace robots {

class Level {
 public:
	enum class MoveResult { kBlocked, kMoved, kInteracted };
	struct MoveOutcome {
		MoveResult result;
		int target_index = -1;
		int previous_health = 0;
	};
	enum class AbilityResult {
		kUsed,
		kUnknown,
		kOverloaded,
		kNoEnergy,
		kInvalidTarget
	};

	Level(int width, int height);
	const GameField& field() const { return field_; }
	const RobotFactory& factory() const { return factory_; }
	const std::vector<Robot>& robots() const { return robots_; }
	const Robot& player() const { return robots_.front(); }
	bool LearnPlayerAbility(AbilityKind kind);
	bool UpgradePlayerAbility(AbilityKind kind);
	bool UsePlayerItem(ItemKind item);
	void AddStatus(std::size_t index, std::unique_ptr<IStatus> status);
	void HealRobot(std::size_t index, int amount);
	int FindRobotAt(Position position) const;
	int CountEnemies() const;
	std::array<Position, 4> ShuffledDirections();
	bool IsFree(Position position) const;
	void EnterCell(std::size_t robot_index, Position destination);
	void DamageRobot(std::size_t attacker_index, std::size_t target_index,
	                 int damage);
	AbilityResult UseAbility(std::size_t robot_index, AbilityKind kind,
	                         std::optional<Position> target = std::nullopt);

	MoveOutcome TryMove(std::size_t robot_index, Position direction,
	                    int& movement_points);
	void FinishTurn();

 private:
	static constexpr int kFactorySpawnInterval = 8;
	static constexpr int kInitialEnemies = 2;
	static constexpr int kExperiencePerEnemy = 50;

	Position FindRandomFreeCell();
	Position ChooseCell(const std::vector<Position>& positions);
	void PlaceInitialRobots();
	void PlaceRobotOnCell(Robot& robot, Position destination);
	void UpdateFactory();
	void AssignEnemyAbility(Robot& enemy);
	void AwardExperience(const Robot& target, bool caused_by_player_team);

	RandomGenerator random_;
	GameField field_;
	RobotFactory factory_;
	std::vector<Robot> robots_;
};

}

#endif  