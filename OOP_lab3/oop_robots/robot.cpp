#include "robot.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

namespace robots {

Robot::Robot(int max_health, int attack, int max_energy, Role role,
             Position position, int experience_to_next_rank, int speed, int initial_rank)
    : role_(role) {
	if (role != Role::kPlayer && role != Role::kTeammate && role != Role::kEnemy) {
		throw std::invalid_argument("Invalid robot role");
	}
	set_max_health(max_health);
	set_health(max_health);
	set_attack(attack);
	set_max_energy(max_energy);
	set_energy(max_energy);
	set_experience_to_next_rank(experience_to_next_rank);
	set_speed(speed);
	set_position(position);
	if (initial_rank < 1 || (initial_rank != 1 && !IsEnemy())) {
		throw std::invalid_argument("Invalid initial rank");
	}
	if (initial_rank > 1) {
		const int gained = initial_rank - 1;
		const long long threshold = static_cast<long long>(experience_to_next_rank_) +
		                            static_cast<long long>(gained) * kThresholdPerRank;
		experience_to_next_rank_ = static_cast<int>(
		    std::min(threshold, static_cast<long long>(std::numeric_limits<int>::max())));
		GainRanks(gained);
		set_health(max_health_);
		set_energy(max_energy_);
	}
	if (IsPlayer()) {
		inventory_.emplace();
	}
}

Robot::Robot(int max_health, int attack, int max_energy, Role role, Position position,
             int threshold, int speed, int rank, int health, int energy, int experience)
    : Robot(max_health, attack, max_energy, role, position, threshold, speed) {
	if (rank < 1 || (role == Role::kTeammate && rank != 1)) {
		throw std::invalid_argument("Invalid restored rank");
	}
	set_health(health);
	set_energy(energy);
	set_experience(experience);
	rank_ = rank;
}

void Robot::set_health(int health) {
	if (health < 0 || health > max_health_) {
		throw std::invalid_argument("Invalid health");
	}
	health_ = health;
}

void Robot::set_max_health(int max_health) {
	if (max_health <= 0 || max_health < health_) {
		throw std::invalid_argument("Invalid max health");
	}
	max_health_ = max_health;
}

void Robot::set_attack(int attack) {
	if (attack < 0) {
		throw std::invalid_argument("Invalid attack");
	}
	attack_ = attack;
}

void Robot::set_energy(int energy) {
	if (energy < 0 || energy > max_energy_) {
		throw std::invalid_argument("Invalid energy");
	}
	energy_ = energy;
}

void Robot::set_max_energy(int max_energy) {
	if (max_energy < energy_) {
		throw std::invalid_argument("Invalid max energy");
	}
	max_energy_ = max_energy;
}

void Robot::set_experience(int experience) {
	if (experience < 0 || experience >= experience_to_next_rank_) {
		throw std::invalid_argument("Invalid experience");
	}
	experience_ = experience;
}

void Robot::set_experience_to_next_rank(int threshold) {
	if (threshold <= experience_) {
		throw std::invalid_argument("Invalid experience threshold");
	}
	experience_to_next_rank_ = threshold;
}

void Robot::set_speed(int speed) {
	if (speed <= 0) {
		throw std::invalid_argument("Invalid speed");
	}
	speed_ = speed;
}

void Robot::set_position(Position position) {
	if (position.x < 0 || position.y < 0) {
		throw std::invalid_argument("Invalid position");
	}
	position_ = position;
}

void Robot::TakeDamage(int damage) {
	if (damage > 0 && IsAlive()) {
		set_health(health_ - std::min(statuses_.AbsorbDamage(damage), health_));
	}
}

void Robot::Heal(int amount) {
	if (amount > 0) {
		set_health(health_ + std::min(amount, max_health_ - health_));
	}
}

void Robot::Interact(Robot& other) {
	if (IsOnSameTeam(other)) {
		other.Heal(kHealAmount);
	} else {
		other.TakeDamage(attack());
	}
}

void Robot::AddExperience(int amount) {
	if (amount <= 0) {
		return;
	}

	long long experience = static_cast<long long>(experience_) + amount;
	int threshold = experience_to_next_rank_;
	int gained_ranks = 0;
	constexpr int kMaxValue = std::numeric_limits<int>::max();
	while (experience >= threshold) {
		experience -= threshold;
		threshold += std::min(kThresholdPerRank, kMaxValue - threshold);
		++gained_ranks;
	}

	experience_to_next_rank_ = threshold;
	experience_ = static_cast<int>(experience);
	GainRanks(gained_ranks);
}

void Robot::GainRanks(int count) {
	const int maximum = std::numeric_limits<int>::max();
	rank_ += std::min(count, maximum - rank_);
	const auto increase = [count, maximum](int value, int per_rank) {
		return static_cast<int>(std::min(static_cast<long long>(count) * per_rank,
		                                 static_cast<long long>(maximum - value)));
	};
	max_health_ += increase(max_health_, kHealthPerRank);
	attack_ += increase(attack_, kAttackPerRank);
	max_energy_ += increase(max_energy_, kEnergyPerRank);
}

void Robot::RestoreEnergy(int amount) {
	if (amount > 0) {
		set_energy(energy_ + std::min(amount, max_energy_ - energy_));
	}
}

bool Robot::SpendEnergy(int amount) {
	if (amount <= 0 || energy_ < amount) {
		return false;
	}
	set_energy(energy_ - amount);
	return true;
}

int Robot::attack() const {
	const int bonus = inventory_ ? inventory_->AttackBonus() : 0;
	return attack_ + std::min(bonus, std::numeric_limits<int>::max() - attack_);
}

bool Robot::FinishTurn() {
	if (!IsAlive()) {
		return false;
	}

	const bool caused_by_player_team = statuses_.EndTurn(*this);
	if (IsAlive()) {
		RestoreEnergy();
		if (inventory_) {
			inventory_->EndTurn();
		}
	}
	return caused_by_player_team;
}

}
