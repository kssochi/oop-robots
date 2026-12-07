#ifndef OOP_ROBOTS_SLOW_STATUS_H_
#define OOP_ROBOTS_SLOW_STATUS_H_

#include "status.h"

namespace robots {

class SlowStatus final : public Status {
 public:
	explicit SlowStatus(int turns = kDuration);
	int turns_left() const { return turns_left_; }
	StatusKind kind() const override { return StatusKind::kSlow; }
	std::string_view name() const override { return "Slow"; }
	bool IsExpired() const override { return turns_left_ == 0; }
	void Merge(const IStatus& other) override;
	bool EndTurn(Robot& robot) override;
	bool BlocksMovement() const override { return !IsExpired(); }

 private:
	static constexpr int kDuration = 1;
	int turns_left_ = kDuration;
};

}

#endif
