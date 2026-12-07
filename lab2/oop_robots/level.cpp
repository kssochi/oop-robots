#include "level.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

#include "level_generator.h"
#include "targeted_ability.h"

namespace robots {

Level::Level(int width, int height)
    : field_(width, height),
      factory_(
          LevelGenerator().Generate(field_, random_, kFactorySpawnInterval)) {
	PlaceInitialRobots();
}

Position Level::ChooseCell(const std::vector<Position>& positions) {
	if (positions.empty()) {
		throw std::runtime_error("No free cells");
	}
	return positions[random_.GetInt(0, static_cast<int>(positions.size()) - 1)];
}

Position Level::FindRandomFreeCell() {
	std::vector<Position> positions;
	for (int y = 0; y < field_.height(); ++y) {
		for (int x = 0; x < field_.width(); ++x) {
			if (IsFree({x, y})) {
				positions.push_back({x, y});
			}
		}
	}
	return ChooseCell(positions);
}

void Level::PlaceInitialRobots() {
	constexpr int kPlayerHealth = 100;
	constexpr int kPlayerAttack = 20;
	constexpr int kPlayerEnergy = 50;
	constexpr int kTeammateHealth = 90;
	constexpr int kTeammateAttack = 15;
	constexpr int kTeammateEnergy = 40;

	robots_.emplace_back(kPlayerHealth, kPlayerAttack, kPlayerEnergy,
	                     Robot::Role::kPlayer, FindRandomFreeCell());
	robots_.emplace_back(kTeammateHealth, kTeammateAttack, kTeammateEnergy,
	                     Robot::Role::kTeammate, FindRandomFreeCell());
	for (int enemy = 0; enemy < kInitialEnemies; ++enemy) {
		Robot enemy_robot = factory_.CreateInitialEnemy(FindRandomFreeCell());
		AssignEnemyAbility(enemy_robot);
		robots_.push_back(std::move(enemy_robot));
	}
}

int Level::FindRobotAt(Position position) const {
	for (std::size_t index = 0; index < robots_.size(); ++index) {
		const Robot& robot = robots_[index];
		if (robot.IsAlive() && robot.position() == position) {
			return static_cast<int>(index);
		}
	}
	return -1;
}

int Level::CountEnemies() const {
	return static_cast<int>(std::count_if(
	    robots_.begin(), robots_.end(),
	    [](const Robot& robot) { return robot.IsAlive() && robot.IsEnemy(); }));
}

bool Level::IsFree(Position position) const {
	return field_.IsPassable(position) && FindRobotAt(position) == -1;
}

std::array<Position, 4> Level::ShuffledDirections() {
	auto directions = kCardinalDirections;
	for (int index = 0; index < static_cast<int>(directions.size()) - 1;
	     ++index) {
		const int other =
		    random_.GetInt(index, static_cast<int>(directions.size()) - 1);
		std::swap(directions[index], directions[other]);
	}
	return directions;
}

Level::MoveOutcome Level::TryMove(std::size_t robot_index, Position direction,
                                  int& movement_points) {
	Robot& robot = robots_.at(robot_index);
	const auto& directions = kCardinalDirections;
	const bool adjacent = std::find(directions.begin(), directions.end(),
	                                direction) != directions.end();
	if (!robot.IsAlive() || robot.statuses().BlocksMovement() ||
	    movement_points <= 0 || !adjacent) {
		return {MoveResult::kBlocked};
	}

	const Position destination{robot.x() + direction.x, robot.y() + direction.y};
	if (!field_.IsPassable(destination)) {
		return {MoveResult::kBlocked};
	}
	const int cost = field_.movement_cost(destination.x, destination.y);
	if (cost > movement_points) {
		return {MoveResult::kBlocked};
	}

	const int target_index = FindRobotAt(destination);
	if (target_index >= 0) {
		Robot& target = robots_[target_index];
		const int previous_health = target.health();
		robot.Interact(target);
		AwardExperience(target, !robot.IsEnemy());
		movement_points -= cost;
		return {MoveResult::kInteracted, target_index, previous_health};
	}

	PlaceRobotOnCell(robot, destination);
	movement_points -= cost;
	return {MoveResult::kMoved};
}

void Level::EnterCell(std::size_t robot_index, Position destination) {
	Robot& robot = robots_.at(robot_index);
	if (!robot.IsAlive() || !IsFree(destination)) {
		throw std::invalid_argument("The destination cell is not available");
	}

	PlaceRobotOnCell(robot, destination);
}

void Level::PlaceRobotOnCell(Robot& robot, Position destination) {
	robot.set_position(destination);
	field_.ApplyCellStatuses(destination.x, destination.y, robot, random_);
}

Level::AbilityResult Level::UseAbility(std::size_t robot_index,
                                       AbilityKind kind,
                                       std::optional<Position> target) {
	Robot& user = robots_.at(robot_index);
	IAbility* ability = user.abilities().Find(kind);
	if (!user.IsAlive() || !ability) {
		return AbilityResult::kUnknown;
	}
	if (user.statuses().ConsumeAbilityBlock()) {
		return AbilityResult::kOverloaded;
	}
	if (user.energy() < ability->energy_cost()) {
		return AbilityResult::kNoEnergy;
	}
	if (auto* targeted = dynamic_cast<TargetedAbility*>(ability)) {
		if (!target) {
			return AbilityResult::kInvalidTarget;
		}
		targeted->SetTarget(*target);
	}
	if (!ability->CanApply(*this, robot_index)) {
		return AbilityResult::kInvalidTarget;
	}

	user.SpendEnergy(ability->energy_cost());
	ability->Apply(*this, robot_index);
	return AbilityResult::kUsed;
}

void Level::DamageRobot(std::size_t attacker_index, std::size_t target_index,
                        int damage) {
	const Robot& attacker = robots_.at(attacker_index);
	Robot& target = robots_.at(target_index);
	if (attacker.IsAlive() && target.IsAlive()) {
		target.TakeDamage(damage);
		AwardExperience(target, !attacker.IsEnemy());
	}
}

void Level::AwardExperience(const Robot& target, bool caused_by_player_team) {
	if (!target.IsAlive() && target.IsEnemy() && caused_by_player_team &&
	    player().IsAlive()) {
		robots_.front().AddExperience(kExperiencePerEnemy);
	}
}

void Level::AssignEnemyAbility(Robot& enemy) {
	constexpr std::array kEnemyAbilities{AbilityKind::kHeal,
	                                     AbilityKind::kTeleport};
	const int index =
	    random_.GetInt(0, static_cast<int>(kEnemyAbilities.size()) - 1);
	enemy.abilities().Learn(kEnemyAbilities[index]);
}

void Level::UpdateFactory() {
	factory_.AdvanceTurn();
	if (!factory_.CanSpawn()) {
		return;
	}

	std::vector<Position> possible_cells;
	for (const Position cell : factory_.NeighboringCells()) {
		if (IsFree(cell)) {
			possible_cells.push_back(cell);
		}
	}
	if (!possible_cells.empty()) {
		Robot enemy = factory_.CreateEnemy(ChooseCell(possible_cells));
		AssignEnemyAbility(enemy);
		robots_.push_back(std::move(enemy));
		factory_.ResetSpawnTimer();
	}
}

void Level::FinishTurn() {
	for (Robot& robot : robots_) {
		const bool caused_by_player_team = robot.FinishTurn();
		AwardExperience(robot, caused_by_player_team);
	}
	if (player().IsAlive() && CountEnemies() > 0) {
		UpdateFactory();
	}
}

bool Level::LearnPlayerAbility(AbilityKind kind) {
	return robots_.front().abilities().Learn(kind);
}

bool Level::UpgradePlayerAbility(AbilityKind kind) {
	return robots_.front().abilities().Upgrade(kind);
}

bool Level::UsePlayerItem(ItemKind item) {
	Robot& player = robots_.front();
	return player.inventory()->Use(item, player);
}

void Level::AddStatus(std::size_t index, std::unique_ptr<IStatus> status) {
	Robot& robot = robots_.at(index);
	if (robot.IsAlive()) {
		robot.statuses().Add(std::move(status), robot);
	}
}

void Level::HealRobot(std::size_t index, int amount) {
	Robot& robot = robots_.at(index);
	if (robot.IsAlive()) {
		robot.Heal(amount);
	}
}

}  