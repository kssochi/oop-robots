#ifndef OOP_ROBOTS_GAME_H_
#define OOP_ROBOTS_GAME_H_

#include <cstddef>

#include "computer_player.h"
#include "console_input.h"
#include "console_renderer.h"
#include "level.h"
#include "position.h"

namespace robots {

class Game {
 public:
	Game(int width = kDefaultWidth, int height = kDefaultHeight);
	void Run();

 private:
	static constexpr int kDefaultWidth = 10;
	static constexpr int kDefaultHeight = 10;

	bool IsFinished() const;
	void ChooseStartingAbility();
	void HandleRankUps();
	void UsePlayerAbility();
	void UsePlayerItem();
	void PlayPlayerTurn();
	void PlayComputerTurns();
	bool MoveComputerRobot(std::size_t index, int& movement_points);
	Level::MoveResult MoveRobot(std::size_t index, Position direction,
	                            int& movement_points);

	Level level_;
	ConsoleInput input_;
	ConsoleRenderer renderer_;
	ComputerPlayer computer_;
	int turn_number_ = 1;
	int rewarded_rank_ = 1;
	bool quit_requested_ = false;
};

}  

#endif  
