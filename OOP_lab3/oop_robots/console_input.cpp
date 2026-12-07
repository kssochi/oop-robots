#include "console_input.h"

#include <cctype>
#include <cstdio>
#include <fstream>
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <sstream>
#include <string>

#if defined(_WIN32)
#include <conio.h>
#include <io.h>
#elif defined(__unix__) || defined(__APPLE__)
#include <termios.h>
#include <unistd.h>
#endif

namespace robots {

ConsoleInput::ConsoleInput() : keys_(kDefaultKeys) {}

bool ConsoleInput::LoadBindings(const std::string& path) {
	std::array<char, kCommandCount> next{};
	std::ifstream file(path);
	std::string line;
	while (std::getline(file, line)) {
		std::istringstream row(line);
		char command, key, extra;
		if (!(row >> command >> key) || (row >> extra)) { keys_ = kDefaultKeys; return false; }
		const auto found = std::find(kDefaultKeys.begin(), kDefaultKeys.end(), command);
		const auto index = static_cast<std::size_t>(found - kDefaultKeys.begin());
		key = static_cast<char>(std::toupper(static_cast<unsigned char>(key)));
		if (found == kDefaultKeys.end() || next[index] ||
		    !std::isgraph(static_cast<unsigned char>(key)) ||
		    std::find(next.begin(), next.end(), key) != next.end()) {
			keys_ = kDefaultKeys;
			return false;
		}
		next[index] = key;
	}
	if (std::find(next.begin(), next.end(), '\0') != next.end() || !file.eof()) {
		keys_ = kDefaultKeys;
		return false;
	}
	keys_ = next;
	return true;
}
std::string ConsoleInput::Bindings() const {
	const std::array<std::string, kCommandCount> names{
	    "up", "left", "down", "right", "ability", "inventory",
	    "view", "end turn", "menu", "save", "load"};
	std::string result;
	for (std::size_t i = 0; i < keys_.size(); ++i) { result += keys_[i]; result += " "+names[i]+" | "; }
	return result;
}
char ConsoleInput::ReadKey() const {
#if defined(_WIN32)
	if (_isatty(_fileno(stdin))) {
		const int key = _getch();
		constexpr int kExtendedKeyPrefix = 224;
		if (key == 0 || key == kExtendedKeyPrefix) { _getch(); return '\0'; }
		return static_cast<char>(key);
	}
#elif defined(__unix__) || defined(__APPLE__)
	if (isatty(STDIN_FILENO)) {
		termios original{};
		if (tcgetattr(STDIN_FILENO, &original) == 0) {
			termios single_key = original;
			single_key.c_lflag &= static_cast<tcflag_t>(~(ICANON | ECHO));
			single_key.c_cc[VMIN] = 1;
			single_key.c_cc[VTIME] = 0;
			if (tcsetattr(STDIN_FILENO, TCSANOW, &single_key) == 0) {
				const int key = std::cin.get();
				tcsetattr(STDIN_FILENO, TCSANOW, &original);
				return key == EOF ? '\0' : static_cast<char>(key);
			}
		}
	}
#endif
	std::string line;
	if (!std::getline(std::cin, line)) { return '\0'; }
	const auto first = line.find_first_not_of(" \t");
	if (first == std::string::npos ||
	    line.find_first_not_of(" \t", first + 1) != std::string::npos) { return '\0'; }
	return line[first];
}

ConsoleInput::Command ConsoleInput::ReadCommand() const {
	const char key = static_cast<char>(std::toupper(static_cast<unsigned char>(ReadKey())));
	if (IsClosed()) { return Command::kMenu; }
	const auto found = std::find(keys_.begin(), keys_.end(), key);
	return found == keys_.end() ? Command::kUnknown :
	    static_cast<Command>(found - keys_.begin());
}

std::optional<Position> ConsoleInput::Direction(Command command) const {
	switch (command) {
		case Command::kUp:
			return Position{0, -1};
		case Command::kLeft:
			return Position{-1, 0};
		case Command::kDown:
			return Position{0, 1};
		case Command::kRight:
			return Position{1, 0};
		default:
			return std::nullopt;
	}
}

std::optional<int> ConsoleInput::ReadNumber(int minimum, int maximum) const {
	std::string line;
	if (!std::getline(std::cin, line)) { return std::nullopt; }
	std::istringstream input(line);
	int value;
	char extra;
	if (input >> value && !(input >> extra) && value >= minimum && value <= maximum) { return value; }
	return std::nullopt;
}

std::optional<Position> ConsoleInput::ReadTarget() const {
	std::string line;
	if (!std::getline(std::cin, line)) { return std::nullopt; }
	std::istringstream input(line);
	Position target;
	char extra;
	if (input >> target.x >> target.y && !(input >> extra)) { return target; }
	return std::nullopt;
}

bool ConsoleInput::IsClosed() const { return !std::cin; }

}
