#ifndef OOP_ROBOTS_PLAYER_ACTIONS_H_
#define OOP_ROBOTS_PLAYER_ACTIONS_H_
#include "console_menus.h"
#include "event_logger.h"
namespace robots {
template<class Renderer, bool SplitLog>
class PlayerActions {
 public:
	using Logger = EventLogger<SplitLog>;
	PlayerActions(ConsoleInput& input, Renderer& renderer, ConsoleMenus<Renderer>& menus, Logger& logger)
	    : input_(input), renderer_(renderer), menus_(menus), logger_(logger) {}
	template<class G>
	bool ResolveRewards(G& game) {
		while (game.NeedsReward() && !game.Lost()) {
			const auto& book = game.level().player().abilities();
			if (!game.CanReward()) { game.SkipUnavailableReward(); continue; }
			const auto kind = menus_.ChooseAbility(book, ConsoleRenderer::AbilityMenu::kRank,
			                                        !game.HasModifier(kNoUpgrades));
			if (!kind) { return false; }
			if (game.Reward(*kind)) { logger_.Write(Logger::kGame, "Rank reward: " + std::string(book.Name(*kind))); }
		}
		return true;
	}
	template<class G>
	void Action(G& game, ConsoleInput::Command command) {
		if (command == ConsoleInput::Command::kAbility) {
			const auto& book = game.level().player().abilities();
			const auto kind = menus_.ChooseAbility(book, ConsoleRenderer::AbilityMenu::kUse);
			if (!kind) { return; }
			std::optional<Position> target;
			if (book.Find(*kind)->target() != AbilityTarget::kNone) {
				renderer_.Message("Target X Y, or press Enter to cancel:");
				target = input_.ReadTarget();
				if (!target) { return; }
			}
			const auto result = game.Ability(*kind, target);
			const std::array names{
			    "Ability used", "Ability unavailable", "Overload blocked ability",
			    "Not enough energy", "Invalid target", "Ability limit reached this turn"};
			std::string message = std::string(book.Name(*kind)) + ": " + names[static_cast<int>(result)];
			if (target) { message += " at " + std::to_string(target->x) + "," + std::to_string(target->y); }
			renderer_.Message(message);
			if (result != Level::AbilityResult::kUsed) { logger_.Write(Logger::kGameError, message); }
		} else if (command == ConsoleInput::Command::kInventory) {
			const auto kind = menus_.ChooseItem(*game.level().player().inventory());
			if (kind) {
				const bool used = game.UseItem(*kind);
				const std::string message = used ? "Item used" : "Item unavailable";
				renderer_.Message(message);
				logger_.Write(used ? Logger::kGame : Logger::kGameError, message);
			}
		} else if (command == ConsoleInput::Command::kView) { renderer_.CycleMode(); }
		else if (command == ConsoleInput::Command::kEndTurn) {
			game.EndTurn(); logger_.Write(Logger::kGame, "Turn ended; computer robots acted");
		} else if (const auto direction = input_.Direction(command)) {
			const auto outcome = game.Move(*direction);
			if (outcome.result == Level::MoveResult::kInteracted) { renderer_.ShowInteraction(outcome); }
			const bool blocked = outcome.result == Level::MoveResult::kBlocked;
			if (blocked) {
				const auto pos = game.level().player().position();
				const std::array reasons{
				    "Unknown", "Inactive turn", "Slowed", "Not enough movement",
				    "Invalid direction", "Outside the field", "Impassable cell"};
				const std::string message = "Blocked move to " + std::to_string(pos.x + direction->x) + "," +
				    std::to_string(pos.y + direction->y) + ": " + reasons[static_cast<int>(outcome.reason)];
				renderer_.Message(message);
				logger_.Write(Logger::kGameError, message);
			}
		} else { renderer_.Message("Unknown command"); logger_.Write(Logger::kGameError, "Unknown command"); }
		for (const auto& event : game.TakeEvents()) { logger_.WriteGameEvent(game.number(), event); }
	}
 private:
	ConsoleInput& input_;
	Renderer& renderer_;
	ConsoleMenus<Renderer>& menus_;
	Logger& logger_;
};
}
#endif
