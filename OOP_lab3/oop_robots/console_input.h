#ifndef OOP_ROBOTS_CONSOLE_INPUT_H_
#define OOP_ROBOTS_CONSOLE_INPUT_H_

#include <optional>
#include <array>
#include <string>

#include "position.h"

namespace robots {

class ConsoleInput {
 public:
	enum class Command {
		kUp, kLeft, kDown, kRight, kAbility, kInventory, kView,
		kEndTurn, kMenu, kSave, kLoad, kUnknown
	};

	ConsoleInput();
	bool LoadBindings(const std::string& path);
	std::string Bindings() const;
	std::optional<int> ReadNumber(int minimum, int maximum) const;
	Command ReadCommand() const;
	std::optional<Position> Direction(Command command) const;
	std::optional<Position> ReadTarget() const;
	bool IsClosed() const;

 private:
	char ReadKey() const;
	static constexpr std::size_t kCommandCount = static_cast<std::size_t>(Command::kUnknown);
	static constexpr std::array<char, kCommandCount> kDefaultKeys{
	    'W', 'A', 'S', 'D', 'C', 'I', 'V', 'E', 'Q', 'K', 'L'};
	std::array<char, kCommandCount> keys_;
};

}

#endif
