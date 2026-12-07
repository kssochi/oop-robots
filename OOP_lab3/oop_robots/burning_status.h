#ifndef OOP_ROBOTS_BURNING_STATUS_H_
#define OOP_ROBOTS_BURNING_STATUS_H_

#include "status.h"

namespace robots {

class BurningStatus final : public Status {
 public:
	static constexpr int kDefaultDuration = 2;
	int turns_left() const { return turns_left_; }
	bool caused_by_player_team() const { return caused_by_player_team_; }

	explicit BurningStatus(int turns, bool caused_by_player_team = false);
	StatusKind kind() const override { return StatusKind::kBurning; }
	std::string_view name() const override { return "Burning"; }
	bool IsExpired() const override { return turns_left_ == 0; }
	void Merge(const IStatus& other) override;
	bool EndTurn(Robot& robot) override;

 private:
	static constexpr int kDamagePerTurn = 5;

	int turns_left_;
	bool caused_by_player_team_;
};

}

#endif
