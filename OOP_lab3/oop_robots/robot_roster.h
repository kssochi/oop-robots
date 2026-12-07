#ifndef OOP_ROBOTS_ROBOT_ROSTER_H_
#define OOP_ROBOTS_ROBOT_ROSTER_H_

#include <vector>
#include "robot.h"

namespace robots {

class RobotRoster {
 public:
	explicit RobotRoster(std::vector<Robot> robots);
	RobotRoster(std::vector<Robot> robots, std::vector<int> ids, int next_id);
	const std::vector<Robot>& robots() const { return robots_; }
	const Robot& player() const { return robots_.front(); }
	Robot& At(std::size_t index) { return robots_.at(index); }
	const Robot& At(std::size_t index) const { return robots_.at(index); }
	int Id(std::size_t index) const { return ids_.at(index); }
	int next_id() const { return next_id_; }
	int FindAt(Position position) const;
	int CountEnemies() const;
	int Add(Robot robot);
	void RemoveDestroyed();
	void CarryPlayerFrom(RobotRoster& previous);

 private:
	void Validate() const;
	std::vector<Robot> robots_;
	std::vector<int> ids_;
	int next_id_ = 1;
};

}
#endif
