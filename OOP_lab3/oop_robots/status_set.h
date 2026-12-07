#ifndef OOP_ROBOTS_STATUS_SET_H_
#define OOP_ROBOTS_STATUS_SET_H_

#include <memory>
#include <string_view>
#include <vector>

#include "i_status.h"

namespace robots {

class StatusSet {
 public:
	void Add(std::unique_ptr<IStatus> status, Robot& robot);
	bool BlocksMovement() const;
	bool ConsumeAbilityBlock();
	int AbsorbDamage(int damage);
	bool EndTurn(Robot& robot);
	std::vector<std::string_view> Names() const;
	std::vector<const IStatus*> ActiveStatuses() const;

 private:
	void RemoveExpired();

	std::vector<std::unique_ptr<IStatus>> statuses_;
};

}

#endif
