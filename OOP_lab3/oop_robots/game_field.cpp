#include "game_field.h"

#include <algorithm>
#include <cstdlib>
#include <stdexcept>

namespace robots {

GameField::GameField(int width, int height) {
	if (width < kMinSize || width > kMaxSize || height < kMinSize ||
	    height > kMaxSize) {
		throw std::invalid_argument("Invalid field size");
	}

	cells_ = std::vector<std::vector<Cell>>(height, std::vector<Cell>(width));
}

int GameField::width() const {
	return cells_.empty() ? 0 : static_cast<int>(cells_.front().size());
}

int GameField::height() const { return static_cast<int>(cells_.size()); }

bool GameField::IsInside(int x, int y) const {
	return x >= 0 && x < width() && y >= 0 && y < height();
}

bool GameField::IsPassable(Position position) const {
	return IsInside(position.x, position.y) &&
	       cells_[position.y][position.x].IsPassable();
}

void GameField::set_passable(int x, int y, bool value) {
	CheckedCell(x, y).set_passable(value);
}

int GameField::movement_cost(int x, int y) const {
	return cell_at(x, y).movement_cost();
}

void GameField::set_movement_cost(int x, int y, int value) {
	CheckedCell(x, y).set_movement_cost(value);
}

void GameField::GenerateRandomCells(RandomGenerator& random) {
	const int columns = width();
	const int rows = height();
	for (int y = 0; y < rows; y++) {
		for (int x = 0; x < columns; x++) {
			cells_[y][x] = Cell(true,
			    random.GetInt(Cell::kNormalMovementCost, Cell::kMaxMovementCost));
		}
	}


	constexpr int kPercentScale = 100;
	constexpr int kMinObstaclePercent = 8;
	constexpr int kMaxObstaclePercent = 15;
	const int cell_count = columns * rows;
	const int min_obstacles =
	    std::max(1, cell_count * kMinObstaclePercent / kPercentScale);
	const int max_obstacles =
	    std::max(min_obstacles, cell_count * kMaxObstaclePercent / kPercentScale);
	const int obstacle_count = random.GetInt(min_obstacles, max_obstacles);

	int placed = 0;

	while (placed < obstacle_count) {
		const int x = random.GetInt(0, columns - 1);
		const int y = random.GetInt(0, rows - 1);

		if (!cells_[y][x].IsPassable()) {
			continue;
		}

		cells_[y][x].set_passable(false);
		placed++;
	}
}

const Cell& GameField::cell_at(int x, int y) const {
	return cells_.at(y).at(x);
}

void GameField::AddCellStatus(int x, int y, StatusKind kind) {
	CheckedCell(x, y).AddStatus(kind);
}

void GameField::ApplyCellStatuses(int x, int y, Robot& robot,
                                  RandomGenerator& random) {
	CheckedCell(x, y).ApplyStatuses(robot, random);
}

Cell& GameField::CheckedCell(int x, int y) { return cells_.at(y).at(x); }

bool GameField::HasConnectedPaths() const {
	int walkable_count = 0;
	Position first_cell;
	for (int y = 0; y < height(); ++y) {
		for (int x = 0; x < width(); ++x) {
			if (IsPassable({x, y})) {
				if (walkable_count == 0) { first_cell = {x, y}; }
				++walkable_count;
			}
		}
	}
	if (walkable_count == 0) {
		return false;
	}

	std::vector<std::vector<bool>> visited(height(),
	                                       std::vector<bool>(width()));
	std::vector<Position> queue{first_cell};
	visited[first_cell.y][first_cell.x] = true;
	for (std::size_t index = 0; index < queue.size(); ++index) {
		const Position current = queue[index];
		for (const Position direction : kCardinalDirections) {
			const Position next{current.x + direction.x, current.y + direction.y};
			if (IsPassable(next) && !visited[next.y][next.x]) {
				visited[next.y][next.x] = true;
				queue.push_back(next);
			}
		}
	}
	return queue.size() == static_cast<std::size_t>(walkable_count);
}

bool GameField::HasClearShot(Position from, Position to) const {
	if (!IsPassable(from) || !IsPassable(to)) {
		return false;
	}

	const int dx = std::abs(to.x - from.x);
	const int dy = std::abs(to.y - from.y);
	const int step_x = to.x > from.x ? 1 : -1;
	const int step_y = to.y > from.y ? 1 : -1;
	Position current = from;
	int crossed_x = 0;
	int crossed_y = 0;

	while (!(current == to)) {
		const int next_x = (2 * crossed_x + 1) * dy;
		const int next_y = (2 * crossed_y + 1) * dx;
		if (next_x == next_y) {
			if (!IsPassable({current.x + step_x, current.y}) &&
			    !IsPassable({current.x, current.y + step_y})) {
				return false;
			}
			current.x += step_x;
			current.y += step_y;
			++crossed_x;
			++crossed_y;
		} else if (next_x < next_y) {
			current.x += step_x;
			++crossed_x;
		} else {
			current.y += step_y;
			++crossed_y;
		}
		if (!IsPassable(current)) {
			return false;
		}
	}
	return true;
}

}
