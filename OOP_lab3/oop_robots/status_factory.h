#ifndef OOP_ROBOTS_STATUS_FACTORY_H_
#define OOP_ROBOTS_STATUS_FACTORY_H_

#include <memory>
#include "i_status.h"

namespace robots {

class RandomGenerator;

class StatusFactory {
 public:
	std::unique_ptr<IStatus> Create(StatusKind kind, RandomGenerator& random) const;
};

}
#endif
