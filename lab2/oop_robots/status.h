#ifndef OOP_ROBOTS_STATUS_H_
#define OOP_ROBOTS_STATUS_H_

#include "i_status.h"

namespace robots {

class Status : public IStatus {
 public:
	void OnApply(Robot&) override {}
	bool EndTurn(Robot&) override { return false; }
	bool BlocksMovement() const override { return false; }
	bool ConsumeAbilityBlock() override { return false; }
	int AbsorbDamage(int damage) override { return damage; }
};

} 

#endif  
