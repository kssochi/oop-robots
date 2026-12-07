#include "slow_status.h"

#include <algorithm>
#include <limits>

namespace robots {

void SlowStatus::Merge(const IStatus& other) {
	const auto* slow = dynamic_cast<const SlowStatus*>(&other);
	if (slow) {
		turns_left_ += std::min(slow->turns_left_,
		                        std::numeric_limits<int>::max() - turns_left_);
	}
}

bool SlowStatus::EndTurn(Robot&) {
	if (!IsExpired()) {
		--turns_left_;
	}
	return false;
}

}  