#include "robot_roster.h"

#include <algorithm>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>

namespace robots {

RobotRoster::RobotRoster(std::vector<Robot> robots) : robots_(std::move(robots)) {
	for (std::size_t i = 0; i < robots_.size(); ++i) {
		if (next_id_ == std::numeric_limits<int>::max()) {
			throw std::overflow_error("Too many robots");
		}
		ids_.push_back(next_id_++);
	}
	Validate();
}

RobotRoster::RobotRoster(std::vector<Robot> robots, std::vector<int> ids, int next_id)
    : robots_(std::move(robots)), ids_(std::move(ids)), next_id_(next_id) {
	Validate();
}

void RobotRoster::Validate() const {
	if (robots_.empty() || !robots_.front().IsPlayer() || ids_.size() != robots_.size() ||
	    ids_.front() != 1 || next_id_ <= ids_.back()) {
		throw std::invalid_argument("Invalid robot roster");
	}
	std::set<std::pair<int, int>> occupied;
	for (std::size_t i = 0; i < robots_.size(); ++i) {
		const Robot& robot = robots_[i];
		if (i != 0 && (robot.IsPlayer() || ids_[i] <= ids_[i - 1])) {
			throw std::invalid_argument("Invalid robot identity");
		}
		if (robot.IsAlive() && !occupied.emplace(robot.x(), robot.y()).second) {
			throw std::invalid_argument("Two robots occupy the same cell");
		}
	}
}

int RobotRoster::FindAt(Position position) const {
	for (std::size_t i = 0; i < robots_.size(); ++i) {
		if (robots_[i].IsAlive() && robots_[i].position() == position) {
			return static_cast<int>(i);
		}
	}
	return -1;
}

int RobotRoster::CountEnemies() const {
	return static_cast<int>(std::count_if(robots_.begin(), robots_.end(),
	    [](const Robot& robot) { return robot.IsAlive() && robot.IsEnemy(); }));
}

int RobotRoster::Add(Robot robot) {
	if (robot.IsPlayer() || !robot.IsAlive() || FindAt(robot.position()) != -1) {
		throw std::invalid_argument("Invalid new robot");
	}
	if (next_id_ == std::numeric_limits<int>::max()) {
		throw std::overflow_error("Robot identity limit reached");
	}
	ids_.push_back(next_id_);
	try {
		robots_.push_back(std::move(robot));
	} catch (...) {
		ids_.pop_back();
		throw;
	}
	return next_id_++;
}

void RobotRoster::RemoveDestroyed() {
	std::size_t write = 1;
	for (std::size_t read = 1; read < robots_.size(); ++read) {
		if (!robots_[read].IsAlive()) { continue; }
		if (write != read) {
			robots_[write] = std::move(robots_[read]);
			ids_[write] = ids_[read];
		}
		++write;
	}
	robots_.erase(robots_.begin() + write, robots_.end());
	ids_.erase(ids_.begin() + write, ids_.end());
}

void RobotRoster::CarryPlayerFrom(RobotRoster& previous) {
	if (&previous == this || !previous.player().IsAlive()) {
		throw std::invalid_argument("Invalid previous player");
	}
	const int available_ids = std::numeric_limits<int>::max() - previous.next_id_;
	if (robots_.size() - 1 > static_cast<std::size_t>(available_ids)) {
		throw std::overflow_error("Robot identity limit reached");
	}
	const Position spawn = player().position();
	const Position old_position = previous.player().position();
	std::swap(robots_.front(), previous.robots_.front());
	robots_.front().set_position(spawn);
	previous.robots_.front().set_position(old_position);
	next_id_ = previous.next_id_;
	for (std::size_t i = 1; i < ids_.size(); ++i) {
		ids_[i] = next_id_++;
	}
}

}
