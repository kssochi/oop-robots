#ifndef OOP_ROBOTS_I_STATUS_H_
#define OOP_ROBOTS_I_STATUS_H_

#include <string_view>

#include "status_kind.h"

namespace robots {

class Robot;

class IStatus {
 public:
	virtual ~IStatus() = 0;
	virtual StatusKind kind() const = 0;
	virtual std::string_view name() const = 0;
	virtual bool IsExpired() const = 0;
	virtual void Merge(const IStatus& other) = 0;
	virtual void OnApply(Robot& robot) = 0;
	virtual bool EndTurn(Robot& robot) = 0;
	virtual bool BlocksMovement() const = 0;
	virtual bool ConsumeAbilityBlock() = 0;
	virtual int AbsorbDamage(int damage) = 0;
};

inline IStatus::~IStatus() = default;

}  

#endif 