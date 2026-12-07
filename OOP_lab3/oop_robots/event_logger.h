#ifndef OOP_ROBOTS_EVENT_LOGGER_H_
#define OOP_ROBOTS_EVENT_LOGGER_H_
#include <fstream>
#include <functional>
#include <stdexcept>
#include <string>
#include <utility>
#include "game_event.h"
#include "ability_book.h"
namespace robots {
template<bool Split>
class EventLogger {
 public:
	enum Category { kProgram = 1, kGame = 2, kProgramError = 4, kGameError = 8 };
	static constexpr unsigned kAllCategories = kProgram | kGame | kProgramError | kGameError;
	using ErrorHandler = std::function<void(const std::string&)>;
	explicit EventLogger(unsigned mask = 0, ErrorHandler on_error = {})
	    : mask_(mask), on_error_(std::move(on_error)) {
		if (mask & ~kAllCategories) { throw std::invalid_argument("Invalid log mask"); }
	}
	bool Write(Category category, const std::string& message) {
		if (!(mask_ & category)) { return true; }
		const bool separate_error = Split && (category == kProgramError || category == kGameError);
		auto& file = separate_error ? errors_ : events_;
		auto& failed = separate_error ? errors_failed_ : events_failed_;
		const char* path = Split ? (separate_error ? "errors.log" : "events.log") : "game.log";
		if (failed) { return false; }
		if (!file.is_open()) { file.open(path, std::ios::app); }
		if (file) {
			file << '[' << category << "] " << message << '\n';
			file.flush();
		}
		if (file) { return true; }
		failed = true;
		if (on_error_) { on_error_(std::string("Cannot write log: ") + path); }
		return false;
	}
	bool WriteGameEvent(int level_number, const GameEvent& event) {
		if (!(mask_ & kGame)) { return true; }
		const std::string actor = "Robot " + std::to_string(event.actor_id);
		std::string message;
		switch (event.kind) {
			case GameEvent::Kind::kMove:
				message = actor + " moved";
				break;
			case GameEvent::Kind::kInteraction:
				message = actor + " interacted with robot " + std::to_string(event.target_id) +
				          ": HP " + std::to_string(event.previous_health) + " -> " +
				          std::to_string(event.current_health);
				break;
			case GameEvent::Kind::kAbility:
				message = actor + " used " + std::string(AbilityBook().Name(event.ability.value()));
				break;
			case GameEvent::Kind::kRank:
				message = actor + " reached rank " + std::to_string(event.rank);
				break;
			case GameEvent::Kind::kSpawn:
				message = "Factory spawned robot " + std::to_string(event.actor_id);
				break;
		}
		if (event.position) {
			message += event.kind == GameEvent::Kind::kMove ? " to " : " at ";
			message += std::to_string(event.position->x) + "," +
			           std::to_string(event.position->y);
		}
		return Write(kGame, "Level " + std::to_string(level_number) + ": " + message);
	}
 private:
	unsigned mask_;
	ErrorHandler on_error_;
	std::ofstream events_;
	std::ofstream errors_;
	bool events_failed_ = false;
	bool errors_failed_ = false;
};
}
#endif
