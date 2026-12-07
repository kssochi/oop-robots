#ifndef OOP_ROBOTS_OVERLOAD_STATUS_H_
#define OOP_ROBOTS_OVERLOAD_STATUS_H_

#include "status.h"

namespace robots {

class OverloadStatus final : public Status {
 public:
	StatusKind kind() const override { return StatusKind::kOverload; }
	std::string_view name() const override { return "Overload"; }
	bool IsExpired() const override { return !active_; }
	void Merge(const IStatus&) override {}
	bool ConsumeAbilityBlock() override;

 private:
	bool active_ = true;
};

}  // namespace robots

#endif  // OOP_ROBOTS_OVERLOAD_STATUS_H_
