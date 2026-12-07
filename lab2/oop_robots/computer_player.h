#ifndef OOP_ROBOTS_COMPUTER_PLAYER_H_
#define OOP_ROBOTS_COMPUTER_PLAYER_H_

#include <cstddef>

namespace robots {

class Level;

class ComputerPlayer {
 public:
	void HealIfNeeded(Level& level, std::size_t robot_index) const;
	bool TryTeleport(Level& level, std::size_t robot_index) const;
};

} 

#endif 