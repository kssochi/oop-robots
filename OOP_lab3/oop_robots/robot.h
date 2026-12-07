#ifndef OOP_ROBOTS_ROBOT_H_
#define OOP_ROBOTS_ROBOT_H_

#include <optional>

#include "ability_book.h"
#include "inventory.h"
#include "position.h"
#include "status_set.h"

namespace robots {

class Robot {
 public:
	enum class Role { kPlayer, kTeammate, kEnemy };
	static constexpr int kInitialRankThreshold = 100;
	static constexpr int kInitialSpeed = 3;

	Robot(int max_health, int attack, int max_energy, Role role,
	      Position position, int experience_to_next_rank = kInitialRankThreshold,
	      int speed = kInitialSpeed, int initial_rank = 1);

	Robot(int max_health, int attack, int max_energy, Role role, Position position,
	      int threshold, int speed, int rank, int health, int energy, int experience);

	int health() const { return health_; }
	int max_health() const { return max_health_; }
	int attack() const;
	int base_attack() const { return attack_; }
	Role role() const { return role_; }
	int energy() const { return energy_; }
	int max_energy() const { return max_energy_; }
	int experience() const { return experience_; }
	int experience_to_next_rank() const { return experience_to_next_rank_; }
	int rank() const { return rank_; }
	int speed() const { return speed_; }
	int x() const { return position_.x; }
	int y() const { return position_.y; }
	Position position() const { return position_; }
	bool IsPlayer() const { return role_ == Role::kPlayer; }
	bool IsEnemy() const { return role_ == Role::kEnemy; }
	bool IsOnSameTeam(const Robot& other) const {
		return IsEnemy() == other.IsEnemy();
	}

	void set_health(int health);
	void set_max_health(int max_health);
	void set_attack(int attack);
	void set_energy(int energy);
	void set_max_energy(int max_energy);
	void set_experience(int experience);
	void set_experience_to_next_rank(int threshold);
	void set_speed(int speed);
	void set_position(Position position);

	void TakeDamage(int damage);
	void Heal(int amount);
	void Interact(Robot& other);
	void AddExperience(int amount);
	void RestoreEnergy(int amount = kEnergyPerTurn);
	bool SpendEnergy(int amount);
	AbilityBook& abilities() { return abilities_; }
	const AbilityBook& abilities() const { return abilities_; }
	StatusSet& statuses() { return statuses_; }
	const StatusSet& statuses() const { return statuses_; }
	Inventory* inventory() { return inventory_ ? &*inventory_ : nullptr; }
	const Inventory* inventory() const {
		return inventory_ ? &*inventory_ : nullptr;
	}
	bool FinishTurn();
	bool IsAlive() const { return health_ > 0; }

 private:
	void GainRanks(int count);
	static constexpr int kHealAmount = 10;
	static constexpr int kEnergyPerTurn = 10;
	static constexpr int kHealthPerRank = 20;
	static constexpr int kAttackPerRank = 5;
	static constexpr int kEnergyPerRank = 10;
	static constexpr int kThresholdPerRank = 50;

	int health_ = 0;
	int max_health_ = 0;
	int attack_ = 0;
	int energy_ = 0;
	int max_energy_ = 0;
	int experience_ = 0;
	int experience_to_next_rank_ = 0;
	int rank_ = 1;
	int speed_ = 0;
	Position position_;
	Role role_;
	AbilityBook abilities_;
	StatusSet statuses_;
	std::optional<Inventory> inventory_;
};

}

#endif
