#ifndef OOP_ROBOTS_APPLICATION_H_
#define OOP_ROBOTS_APPLICATION_H_
#include <variant>
#include <array>
#include <utility>
#include "game.h"
#include "fixed_levels.h"
#include "random_levels.h"
#include "endless_levels.h"
#include "save_system.h"
#include "console_input.h"
#include "console_renderer.h"
#include "event_logger.h"
#include "console_menus.h"
#include "player_actions.h"
namespace robots {
template<class Renderer, bool SplitLog>
class Application {
 public:
	void Run() {
		if (!input_.LoadBindings("controls.txt")) { renderer_.Message("Invalid controls file; using defaults."); }
		renderer_.Message("Logging mask: 1 program, 2 game, 4 program errors, 8 game errors (add values; 0 disables)");
		const auto mask = menus_.ChooseNumber(0, Logger::kAllCategories);
		if (!mask) { return; }
		logger_ = Logger(static_cast<unsigned>(*mask),
		                 [this](const std::string& message) { renderer_.Message(message); });
		logger_.Write(Logger::kProgram, "Application started");
		while (!input_.IsClosed()) {
			renderer_.Message("1 Fixed levels | 2 Random levels | 3 Endless | 4 Load | 0 Exit");
			const auto choice = menus_.ChooseNumber(0, kLoadChoice);
			if (!choice || *choice == 0) { logger_.Write(Logger::kProgram, "Application exited"); return; }
			try {
				if (*choice == kLoadChoice) { Load(); }
				else { Start(*choice); }
				if (!std::holds_alternative<std::monostate>(game_)) { Play(); }
			} catch (const std::exception& error) { ProgramError(error.what()); }
			game_.template emplace<std::monostate>();
		}
	}
 private:
	using FixedGame = Game<FixedLevels>;
	static constexpr int kRandomLevelCount = 3;
	using RandomStrategy = RandomLevels<kRandomLevelCount>;
	using RandomGame = Game<RandomStrategy>;
	using EndlessGame = Game<EndlessLevels>;
	using Session = std::variant<std::monostate, FixedGame, RandomGame, EndlessGame>;
	using Logger = EventLogger<SplitLog>;
	static constexpr int kLoadChoice = 4;
	static_assert(std::is_nothrow_move_assignable_v<Session>, "Session replacement must not throw");
	void ProgramError(const std::string& message) {
		renderer_.Message(message); logger_.Write(Logger::kProgramError, message);
	}
	void Start(int mode) {
		renderer_.Message("Difficulty: 1 Easy | 2 Normal | 3 Hard");
		const auto difficulty = menus_.ChooseNumber(kMinDifficulty, kMaxDifficulty);
		if (!difficulty) { return; }
		RandomGenerator random;
		unsigned modifiers = 0;
		std::array available{kSingleAbility, kRandomStatus, kKeepStatuses, kNoUpgrades};
		for (int index = 0; index < *difficulty - kMinDifficulty; ++index) {
			const int selected = random.GetInt(index, static_cast<int>(available.size()) - 1);
			std::swap(available[index], available[selected]);
			modifiers |= available[index];
		}
		renderer_.Message("Modifiers (1 one ability, 2 random status, "
		                  "4 keep statuses, 8 no upgrades): " + std::to_string(modifiers));
		switch (mode) {
			case FixedLevels::kMode:
				game_.template emplace<FixedGame>(FixedLevels{}, *difficulty, modifiers);
				break;
			case RandomStrategy::kMode:
				game_.template emplace<RandomGame>(RandomStrategy{}, *difficulty, modifiers);
				break;
			case EndlessLevels::kMode:
				game_.template emplace<EndlessGame>(EndlessLevels{}, *difficulty, modifiers);
				break;
		}
		bool chosen = false;
		std::visit([&](auto& game) {
			using T = std::decay_t<decltype(game)>;
			if constexpr (!std::is_same_v<T, std::monostate>) {
				const auto kind = menus_.ChooseAbility(game.level().player().abilities(),
				                                        ConsoleRenderer::AbilityMenu::kStart);
				if (kind) { chosen = game.Learn(*kind); }
			}
		}, game_);
		if (!chosen) { game_.template emplace<std::monostate>(); }
		else { logger_.Write(Logger::kProgram, "New game mode " + std::to_string(mode)); }
	}
	void Load() {
		logger_.Write(Logger::kProgram, "Load requested");
		try {
			Session candidate;
			switch (saves_.Mode("save.txt")) {
				case FixedLevels::kMode:
					candidate.template emplace<FixedGame>(saves_.Load<FixedLevels>("save.txt"));
					break;
				case RandomStrategy::kMode:
					candidate.template emplace<RandomGame>(saves_.Load<RandomStrategy>("save.txt"));
					break;
				case EndlessLevels::kMode:
					candidate.template emplace<EndlessGame>(saves_.Load<EndlessLevels>("save.txt"));
					break;
			}
			game_ = std::move(candidate); renderer_.Message("Loaded.");
			logger_.Write(Logger::kProgram, "Game loaded");
		} catch (const std::exception& error) { ProgramError(error.what()); }
	}
	void Save() {
		logger_.Write(Logger::kProgram, "Save requested");
		try {
			std::visit([&](const auto& game) {
				using T = std::decay_t<decltype(game)>;
				if constexpr (!std::is_same_v<T, std::monostate>) { saves_.Save(game, "save.txt"); }
			}, game_);
			renderer_.Message("Saved."); logger_.Write(Logger::kProgram, "Game saved");
		} catch (const std::exception& error) { ProgramError(error.what()); }
	}
	void Play() {
		while (!input_.IsClosed()) {
			bool active = true;
			std::visit([&](auto& game) {
				using T = std::decay_t<decltype(game)>;
				if constexpr (!std::is_same_v<T, std::monostate>) {
					if (game.Lost()) {
						renderer_.Message("You lost.");
						logger_.Write(Logger::kGame, "Game lost");
						active = false;
						return;
					}
					if (!actions_.ResolveRewards(game)) { active = false; return; }
					if (game.Won()) {
						renderer_.Message("You won!");
						logger_.Write(Logger::kGame, "Game won");
						active = false;
						return;
					}
					if (game.Cleared()) {
						if (!game.NextLevel()) { active = false; return; }
						logger_.Write(Logger::kGame, "Next level " + std::to_string(game.number()));
					}
					renderer_.Message("Level " + std::to_string(game.number()) +
					                  " | movement " + std::to_string(game.movement()));
					renderer_.Render(game.level(), game.turn()); renderer_.Message(input_.Bindings());
				} else { active = false; }
			}, game_);
			if (!active) { return; }
			const auto command = input_.ReadCommand();
			if (command == ConsoleInput::Command::kMenu) { logger_.Write(Logger::kProgram, "Return to menu"); return; }
			if (command == ConsoleInput::Command::kSave) { Save(); continue; }
			if (command == ConsoleInput::Command::kLoad) { Load(); continue; }
			std::visit([&](auto& game) {
				using T = std::decay_t<decltype(game)>;
				if constexpr (!std::is_same_v<T, std::monostate>) { actions_.Action(game, command); }
			}, game_);
		}
	}
	Session game_;
	Renderer renderer_;
	ConsoleInput input_;
	SaveSystem saves_;
	Logger logger_;
	ConsoleMenus<Renderer> menus_{input_, renderer_};
	PlayerActions<Renderer, SplitLog> actions_{input_, renderer_, menus_, logger_};
};
}
#endif
