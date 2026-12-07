#ifndef OOP_ROBOTS_ITEM_PICKUP_STATUS_H_
#define OOP_ROBOTS_ITEM_PICKUP_STATUS_H_

#include "item_kind.h"
#include "status.h"

namespace robots {

class ItemPickupStatus final : public Status {
 public:
	explicit ItemPickupStatus(ItemKind item) : item_(item) {}
	StatusKind kind() const override { return StatusKind::kItem; }
	std::string_view name() const override { return "Item"; }
	bool IsExpired() const override { return true; }
	void Merge(const IStatus&) override {}
	void OnApply(Robot& robot) override;

 private:
	ItemKind item_;
};

} 

#endif  
