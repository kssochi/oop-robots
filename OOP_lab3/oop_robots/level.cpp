#include "level.h"

#include <algorithm>
#include <array>
#include <stdexcept>
#include <utility>

#include "level_generator.h"
#include "robot_creator.h"
#include "targeted_ability.h"
#include "status_factory.h"

namespace robots {

Level::Level(int width, int height, int difficulty)
    : field_(width, height),
      factory_(LevelGenerator().Generate(field_, random_, RobotFactory::kDefaultSpawnInterval,
                                         difficulty)),
      roster_(RobotCreator().CreateInitialRobots(field_, random_, difficulty)),
      difficulty_(difficulty) {}

Level::Level(GameField field, RobotFactory factory, std::vector<Robot> robots,
             int difficulty, RandomGenerator random)
    : Level(std::move(field), std::move(factory), RobotRoster(std::move(robots)),
            difficulty, std::move(random)) {}

Level::Level(GameField field, RobotFactory factory, RobotRoster roster,
             int difficulty, RandomGenerator random)
    : random_(std::move(random)), field_(std::move(field)), factory_(std::move(factory)),
      roster_(std::move(roster)), difficulty_(difficulty) {
	if (difficulty < 1 || !field_.HasConnectedPaths()) {
		throw std::invalid_argument("Invalid level");
	}
	for (std::size_t i = 0; i < robots().size(); ++i) {
		const auto& robot = roster_.At(i);
		if (!field_.IsPassable(robot.position())) {
			throw std::invalid_argument("Invalid robot placement");
		}
	}
	for (int dy = 0; dy < RobotFactory::kSize; ++dy) {
		for (int dx = 0; dx < RobotFactory::kSize; ++dx) {
			const Position cell{factory_.position().x + dx, factory_.position().y + dy};
			if (!field_.IsInside(cell.x, cell.y) || field_.IsPassable(cell)) {
				throw std::invalid_argument("Invalid factory placement");
			}
		}
	}
	bool has_spawn_cell = false;
	for (const auto cell : factory_.NeighboringCells()) {
		if (field_.IsPassable(cell)) { has_spawn_cell = true; break; }
	}
	if (!has_spawn_cell) { throw std::invalid_argument("No factory spawn cell"); }
	RemoveDestroyedRobots();
}

void Level::RemoveDestroyedRobots() { roster_.RemoveDestroyed(); }

std::vector<GameEvent> Level::TakeEvents() {
	return std::exchange(events_, {});
}

void Level::CarryPlayerFrom(Level& previous, bool keep_statuses) {
	roster_.CarryPlayerFrom(previous.roster_);
	Robot& carried = roster_.At(0);
	carried.set_energy(carried.max_energy());
	if (!keep_statuses) { carried.statuses() = StatusSet{}; }
}

void Level::ApplyRandomPlayerStatus() {
	const auto kind = static_cast<StatusKind>(
	    random_.GetInt(0, static_cast<int>(StatusKind::kShield)));
	AddStatus(0, StatusFactory().Create(kind, random_));
}

Position Level::ChooseCell(const std::vector<Position>& positions) {
	if (positions.empty()) {
		throw std::runtime_error("No free cells");
	}
	return positions[random_.GetInt(0, static_cast<int>(positions.size()) - 1)];
}

int Level::FindRobotAt(Position position) const { return roster_.FindAt(position); }

int Level::CountEnemies() const { return roster_.CountEnemies(); }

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
	Robot& robot = roster_.At(robot_index);
	const auto& directions = kCardinalDirections;
	const bool adjacent = std::find(directions.begin(), directions.end(),
	                                direction) != directions.end();
	if (!robot.IsAlive()) {
		return {MoveResult::kBlocked, -1, 0, MoveBlock::kInactive};
	}
	if (robot.statuses().BlocksMovement()) {
		return {MoveResult::kBlocked, -1, 0, MoveBlock::kSlow};
	}
	if (!adjacent) {
		return {MoveResult::kBlocked, -1, 0, MoveBlock::kDirection};
	}
	const Position destination{robot.x() + direction.x, robot.y() + direction.y};
	if (!field_.IsInside(destination.x, destination.y)) {
		return {MoveResult::kBlocked, -1, 0, MoveBlock::kOutside};
	}
	if (!field_.IsPassable(destination)) {
		return {MoveResult::kBlocked, -1, 0, MoveBlock::kWall};
	}
	const int cost = field_.movement_cost(destination.x, destination.y);
	if (cost > movement_points) {
		return {MoveResult::kBlocked, -1, 0, MoveBlock::kNoPoints};
	}

	const int target_index = FindRobotAt(destination);
	if (target_index >= 0) {
		Robot& target = roster_.At(target_index);
		const int previous_health = target.health();
		robot.Interact(target);
		AwardExperience(target, !robot.IsEnemy());
		movement_points -= cost;
		events_.push_back({GameEvent::Kind::kInteraction, roster_.Id(robot_index),
		                   roster_.Id(target_index), std::nullopt, std::nullopt,
		                   previous_health, target.health()});
		return {MoveResult::kInteracted, roster_.Id(target_index), previous_health,
		        MoveBlock::kNone, target.health(), robot.IsOnSameTeam(target)};
	}

	PlaceRobotOnCell(robot, destination);
	movement_points -= cost;
	events_.push_back({GameEvent::Kind::kMove, roster_.Id(robot_index), 0, destination});
	return {MoveResult::kMoved};
}

void Level::EnterCell(std::size_t robot_index, Position destination) {
	Robot& robot = roster_.At(robot_index);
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
	Robot& user = roster_.At(robot_index);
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
	events_.push_back({GameEvent::Kind::kAbility, roster_.Id(robot_index), 0, target, kind});
	return AbilityResult::kUsed;
}

void Level::DamageRobot(std::size_t attacker_index, std::size_t target_index,
                        int damage) {
	const Robot& attacker = roster_.At(attacker_index);
	Robot& target = roster_.At(target_index);
	if (attacker.IsAlive() && target.IsAlive()) {
		target.TakeDamage(damage);
		AwardExperience(target, !attacker.IsEnemy());
	}
}

void Level::AwardExperience(const Robot& target, bool caused_by_player_team) {
	if (!target.IsAlive() && target.IsEnemy() && caused_by_player_team &&
	    player().IsAlive()) {
		const int previous_rank = player().rank();
		roster_.At(0).AddExperience(kExperiencePerEnemy);
		if (player().rank() != previous_rank) {
			GameEvent event{GameEvent::Kind::kRank};
			event.actor_id = roster_.Id(0);
			event.rank = player().rank();
			events_.push_back(event);
		}
	}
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
		const Position position = ChooseCell(possible_cells);
		const int id = roster_.Add(factory_.CreateEnemy(position, random_, difficulty_));
		factory_.ResetSpawnTimer();
		events_.push_back({GameEvent::Kind::kSpawn, id, 0, position});
	}
}

void Level::FinishTurn() {
	for (std::size_t index = 0; index < robots().size(); ++index) {
		Robot& robot = roster_.At(index);
		const bool caused_by_player_team = robot.FinishTurn();
		AwardExperience(robot, caused_by_player_team);
	}
	if (player().IsAlive() && CountEnemies() > 0) {
		UpdateFactory();
	}
}

bool Level::LearnPlayerAbility(AbilityKind kind) {
	return roster_.At(0).abilities().Learn(kind);
}

bool Level::UpgradePlayerAbility(AbilityKind kind) {
	return roster_.At(0).abilities().Upgrade(kind);
}

bool Level::UsePlayerItem(ItemKind item) {
	Robot& player = roster_.At(0);
	return player.inventory()->Use(item, player);
}

void Level::AddStatus(std::size_t index, std::unique_ptr<IStatus> status) {
	Robot& robot = roster_.At(index);
	if (robot.IsAlive()) {
		robot.statuses().Add(std::move(status), robot);
	}
}

void Level::HealRobot(std::size_t index, int amount) {
	Robot& robot = roster_.At(index);
	if (robot.IsAlive()) {
		robot.Heal(amount);
	}
}

}
