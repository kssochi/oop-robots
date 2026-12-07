#include "save_system.h"
#include "endless_levels.h"
#include <climits>
#include <algorithm>
#include "slow_status.h"
#include "overload_status.h"
#include "burning_status.h"
#include "shield_status.h"
namespace robots {
int SaveSystem::Read(std::istream& in, int minimum, int maximum) const {
	int value;
	if (!(in >> value) || value < minimum || value > maximum) { throw std::runtime_error("Invalid save value"); }
	return value;
}
std::pair<int, bool> SaveSystem::ReadHeader(std::istream& in) const {
	std::string magic;
	if (!(in >> magic) || (magic != kSaveMagic && magic != kPreviousSaveMagic)) {
		throw std::runtime_error("Missing or invalid save file");
	}
	const int mode = Read(in, FixedLevels::kMode, EndlessLevels::kMode);
	return {mode, magic == kSaveMagic};
}

int SaveSystem::Mode(const std::string& path) const {
	std::ifstream in(path);
	return ReadHeader(in).first;
}

bool SaveSystem::CheckHeader(std::istream& in, int mode) const {
	const auto [saved_mode, has_ids] = ReadHeader(in);
	if (saved_mode != mode) { throw std::runtime_error("Invalid save header"); }
	return has_ids;
}

void SaveSystem::ValidateProgress(const Level& level, int rank, int movement,
                                  unsigned modifiers) const {
	const Robot& player = level.player();
	if (!player.IsAlive() || level.CountEnemies() == 0 || movement < 0 ||
	    movement > player.speed() || rank != player.rank()) {
		throw std::runtime_error("Invalid saved turn");
	}
	for (const Robot& robot : level.robots()) {
		int learned = 0;
		long long rewards = 0;
		bool enemy_ability = true;
		for (int i = 0; i < static_cast<int>(AbilityKind::kCount); ++i) {
			const auto kind = static_cast<AbilityKind>(i);
			if (!robot.abilities().Find(kind)) { continue; }
			++learned;
			const int upgrades = robot.abilities().UpgradeCount(kind);
			rewards += 1LL + upgrades;
			if (upgrades != 0 && (modifiers & kNoUpgrades)) {
				throw std::runtime_error("Upgrades are forbidden by modifier");
			}
			if (upgrades != 0 || (kind != AbilityKind::kHeal && kind != AbilityKind::kTeleport)) {
				enemy_ability = false;
			}
		}
		if ((robot.IsPlayer() && (learned == 0 || rewards > rank)) ||
		    (robot.IsEnemy() && (learned != 1 || !enemy_ability || robot.rank() != level.difficulty())) ||
		    (!robot.IsPlayer() && !robot.IsEnemy() && (learned != 0 || robot.rank() != 1))) {
			throw std::runtime_error("Invalid saved robot abilities or rank");
		}
	}
}
void SaveSystem::WriteLevel(std::ostream& out, const Level& level) const {
	const auto& field = level.field();
	const auto& factory = level.factory();
	out << field.width() << ' ' << field.height() << ' ' << level.difficulty() << '\n';
	for (int y = 0; y < field.height(); ++y) {
		for (int x = 0; x < field.width(); ++x) {
			const auto& cell = field.cell_at(x, y);
			out << cell.IsPassable() << ' ' << cell.movement_cost() << ' ' << cell.statuses().size();
			for (auto kind : cell.statuses()) { out << ' ' << static_cast<int>(kind); }
			out << '\n';
		}
	}
	out << factory.position().x << ' ' << factory.position().y << ' '
	    << factory.spawn_interval() << ' ' << factory.turns_since_spawn() << '\n';
	out << level.RandomState() << '\n' << level.robots().size() << ' ' << level.next_robot_id();
	for (std::size_t index = 0; index < level.robots().size(); ++index) {
		out << ' ' << level.RobotId(index);
	}
	out << '\n';
	for (const auto& robot : level.robots()) { WriteRobot(out, robot); }
}
Level SaveSystem::ReadLevel(std::istream& in, bool has_robot_ids) const {
	const int width = Read(in, GameField::kMinSize, GameField::kMaxSize);
	const int height = Read(in, GameField::kMinSize, GameField::kMaxSize);
	const int difficulty = Read(in, 1, INT_MAX);
	GameField field(width, height);
	for (int y = 0; y < height; ++y) {
		for (int x = 0; x < width; ++x) {
			const bool passable = Read(in, 0, 1) != 0;
			field.set_passable(x, y, passable);
			field.set_movement_cost(x, y, Read(in, Cell::kNormalMovementCost, Cell::kMaxMovementCost));
			const int count = Read(in, 0, passable ? Cell::kMaxStatuses : 0);
			for (int i = 0; i < count; ++i) {
				const auto kind = static_cast<StatusKind>(
				    Read(in, 0, static_cast<int>(StatusKind::kCount) - 1));
				field.AddCellStatus(x, y, kind);
			}
		}
	}
	const int x = Read(in, 0, width - RobotFactory::kSize);
	const int y = Read(in, 0, height - RobotFactory::kSize);
	const int interval = Read(in, 1, INT_MAX);
	RobotFactory factory({x, y}, interval, Read(in, 0, interval));
	std::string random_state;
	if (!std::getline(in >> std::ws, random_state)) { throw std::runtime_error("Invalid random state"); }
	RandomGenerator random(random_state);
	const int count = Read(in, 1, width * height);
	std::vector<int> ids;
	int next_id = count + 1;
	if (has_robot_ids) {
		next_id = Read(in, 2, INT_MAX);
		for (int i = 0; i < count; ++i) {
			ids.push_back(Read(in, 1, next_id - 1));
		}
	}
	std::vector<Robot> actors;
	for (int i = 0; i < count; ++i) {
		Robot robot = ReadRobot(in, width, height);
		if (!robot.IsAlive()) { throw std::runtime_error("Destroyed robot in save"); }
		actors.push_back(std::move(robot));
	}
	RobotRoster roster = has_robot_ids
	    ? RobotRoster(std::move(actors), std::move(ids), next_id)
	    : RobotRoster(std::move(actors));
	return Level(std::move(field), std::move(factory), std::move(roster),
	             difficulty, std::move(random));
}
void SaveSystem::WriteRobot(std::ostream& out, const Robot& r) const {
	out << static_cast<int>(r.role()) << ' ' << r.x() << ' ' << r.y() << ' ' << r.max_health() << ' '
	    << r.health() << ' ' << r.base_attack() << ' ' << r.max_energy() << ' ' << r.energy() << ' '
	    << r.experience_to_next_rank() << ' ' << r.experience() << ' ' << r.rank() << ' ' << r.speed() << '\n';
	for (int i = 0; i < static_cast<int>(AbilityKind::kCount); ++i) {
		const auto kind = static_cast<AbilityKind>(i);
		out << (r.abilities().Find(kind) ? r.abilities().UpgradeCount(kind) : -1) << ' ';
	}
	out << '\n';
	if (r.inventory()) {
		for (int i = 0; i < static_cast<int>(ItemKind::kCount); ++i) {
			out << r.inventory()->Count(static_cast<ItemKind>(i)) << ' ';
		}
		out << r.inventory()->boost_turns() << '\n';
	}
	const auto statuses = r.statuses().ActiveStatuses();
	out << statuses.size() << '\n';
	for (const auto* status : statuses) {
		out << static_cast<int>(status->kind()) << ' ';
		switch (status->kind()) {
			case StatusKind::kSlow: out << static_cast<const SlowStatus&>(*status).turns_left(); break;
			case StatusKind::kBurning: {
				const auto& burning = static_cast<const BurningStatus&>(*status);
				out << burning.turns_left() << ' ' << burning.caused_by_player_team();
				break;
			}
			case StatusKind::kShield: out << static_cast<const ShieldStatus&>(*status).strength(); break;
			default: break;
		}
		out << '\n';
	}
}
Robot SaveSystem::ReadRobot(std::istream& in, int width, int height) const {
	const auto role = static_cast<Robot::Role>(Read(in, 0, static_cast<int>(Robot::Role::kEnemy)));
	const int x = Read(in, 0, width - 1);
	const int y = Read(in, 0, height - 1);
	const int max_hp = Read(in, 1, INT_MAX), hp = Read(in, 0, max_hp);
	const int attack = Read(in, 0, INT_MAX), max_energy = Read(in, 0, INT_MAX), energy = Read(in, 0, max_energy);
	const int threshold = Read(in, 1, INT_MAX);
	const int xp = Read(in, 0, threshold - 1);
	const int rank = Read(in, 1, INT_MAX);
	const int speed = Read(in, 1, kMaxSavedSpeed);
	Robot r(max_hp, attack, max_energy, role, {x, y}, threshold, speed, rank, hp, energy, xp);
	for (int i = 0; i < static_cast<int>(AbilityKind::kCount); ++i) {
		const auto kind = static_cast<AbilityKind>(i);
		const int count = Read(in, -1, role == Robot::Role::kPlayer ? std::min(rank - 1, kMaxSavedUpgrades) : 0);
		if (count >= 0) {
			r.abilities().Learn(kind);
			for (int j = 0; j < count; ++j) {
				if (!r.abilities().Upgrade(kind)) { throw std::runtime_error("Invalid ability upgrade"); }
			}
		}
	}
	if (r.inventory()) {
		std::array<int, static_cast<std::size_t>(ItemKind::kCount)> counts{};
		for (int& count : counts) { count = Read(in, 0, INT_MAX); }
		*r.inventory() = Inventory(counts, Read(in, 0, INT_MAX));
	}
	const int count = Read(in, 0, kPersistentStatusCount);
	std::array<bool, kPersistentStatusCount> seen{};
	for (int i = 0; i < count; ++i) {
		const int kind = Read(in, 0, kPersistentStatusCount - 1);
		if (seen[kind]) { throw std::runtime_error("Duplicate status"); }
		seen[kind] = true;
		std::unique_ptr<IStatus> status;
		switch (static_cast<StatusKind>(kind)) {
			case StatusKind::kSlow: status = std::make_unique<SlowStatus>(Read(in, 1, INT_MAX)); break;
			case StatusKind::kOverload: status = std::make_unique<OverloadStatus>(); break;
			case StatusKind::kBurning: {
				const int turns = Read(in, 1, INT_MAX);
				const bool player_team = Read(in, 0, 1) != 0;
				status = std::make_unique<BurningStatus>(turns, player_team);
				break;
			}
			case StatusKind::kShield: status = std::make_unique<ShieldStatus>(Read(in, 1, INT_MAX)); break;
			default: throw std::runtime_error("Invalid status");
		}
		r.statuses().Add(std::move(status), r);
	}
	return r;
}
}
