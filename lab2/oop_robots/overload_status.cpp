#include "overload_status.h"

namespace robots {

bool OverloadStatus::ConsumeAbilityBlock() {
	if (!active_) {
		return false;
	}
	active_ = false;
	return true;
}

}  