#ifndef OOP_ROBOTS_LEVEL_H_
#define OOP_ROBOTS_LEVEL_H_

#include <array>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>
#include <string>

#include "ability_kind.h"
#include "game_field.h"
#include "game_event.h"
#include "robot_roster.h"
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
	enum class MoveBlock { kNone, kInactive, kSlow, kNoPoints, kDirection, kOutside, kWall };

	struct MoveOutcome {
		MoveResult result;
		int target_id = -1;
		int previous_health = 0;
		MoveBlock reason = MoveBlock::kNone;
		int current_health = 0;
		bool same_team = false;
	};
	enum class AbilityResult {
		kUsed,
		kUnknown,
		kOverloaded,
		kNoEnergy,
		kInvalidTarget,
		kTurnLimit
	};

	Level(int width, int height, int difficulty = 1);
	Level(GameField field, RobotFactory factory, std::vector<Robot> robots, int difficulty = 1,
	      RandomGenerator random = RandomGenerator{});
	Level(GameField field, RobotFactory factory, RobotRoster roster, int difficulty,
	      RandomGenerator random);
	int difficulty() const { return difficulty_; }
	std::string RandomState() const { return random_.State(); }
	void RemoveDestroyedRobots();
	void CarryPlayerFrom(Level& previous, bool keep_statuses);
	void ApplyRandomPlayerStatus();
	std::vector<GameEvent> TakeEvents();
	const GameField& field() const { return field_; }
	const RobotFactory& factory() const { return factory_; }
	const std::vector<Robot>& robots() const { return roster_.robots(); }
	const Robot& player() const { return roster_.player(); }
	int RobotId(std::size_t index) const { return roster_.Id(index); }
	int next_robot_id() const { return roster_.next_id(); }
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
	static constexpr int kExperiencePerEnemy = 50;

	Position ChooseCell(const std::vector<Position>& positions);
	void PlaceRobotOnCell(Robot& robot, Position destination);
	void UpdateFactory();
	void AwardExperience(const Robot& target, bool caused_by_player_team);

	RandomGenerator random_;
	GameField field_;
	RobotFactory factory_;
	RobotRoster roster_;
	int difficulty_ = 1;
	std::vector<GameEvent> events_;
};

}

#endif
