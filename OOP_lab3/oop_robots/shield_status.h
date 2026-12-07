#ifndef OOP_ROBOTS_SHIELD_STATUS_H_
#define OOP_ROBOTS_SHIELD_STATUS_H_

#include "status.h"

namespace robots {

class ShieldStatus final : public Status {
 public:
	static constexpr int kDefaultStrength = 10;
	int strength() const { return strength_; }
	explicit ShieldStatus(int strength);
	StatusKind kind() const override { return StatusKind::kShield; }
	std::string_view name() const override { return "Shield"; }
	bool IsExpired() const override { return strength_ == 0; }
	void Merge(const IStatus& other) override;
	int AbsorbDamage(int damage) override;

 private:
	int strength_;
};

}

#endif
