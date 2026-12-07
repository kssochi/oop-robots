#ifndef OOP_ROBOTS_GAME_FIELD_H_
#define OOP_ROBOTS_GAME_FIELD_H_

#include <vector>

#include "cell.h"
#include "position.h"
#include "random_generator.h"
#include "status_kind.h"

namespace robots {

class GameField {
 public:
	static constexpr int kMinSize = 5;
	static constexpr int kMaxSize = 30;
	GameField(int width, int height);

	int width() const;
	int height() const;

	bool IsInside(int x, int y) const;
	bool IsPassable(Position position) const;
	bool HasClearShot(Position from, Position to) const;
	bool HasConnectedPaths() const;

	void set_passable(int x, int y, bool value);

	int movement_cost(int x, int y) const;
	void set_movement_cost(int x, int y, int value);

	void GenerateRandomCells(RandomGenerator& random);
	const Cell& cell_at(int x, int y) const;
	void AddCellStatus(int x, int y, StatusKind kind);
	void ApplyCellStatuses(int x, int y, Robot& robot, RandomGenerator& random);

 private:
	Cell& CheckedCell(int x, int y);

	std::vector<std::vector<Cell>> cells_;
};

}

#endif
