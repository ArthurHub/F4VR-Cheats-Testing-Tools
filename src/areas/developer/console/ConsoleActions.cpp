#include "ConsoleActions.h"

#include <string>

#include "Config.h"
#include "ConsoleCommands.h"
#include "f4vr/Console.h"
#include "f4vr/F4VRUtils.h"
#include "strings/Strings.h"

using cheat_tools_vr::strings::g_strings;

namespace
{
    using namespace cheat_tools_vr::actions;
    using namespace cheat_tools_vr::areas::developer::console;

    // the game setting that lets the console run in a Survival save, which the mod sets while bConsoleInSurvival is on
    constexpr auto CONSOLE_IN_SURVIVAL_SETTING = "bEnableConsoleMenuDuringSurvival:General";

    /**
     * Whether the loaded save is in Survival mode, the difficulty the game calls Survival (PlayerCharacter's
     * GetDifficultyLevel, the VR address library's 922962 at 0xF1DBD0).
     */
    bool isSurvival()
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        return player && player->GetDifficultyLevel() == RE::DIFFICULTY_LEVEL::kTrueSurvival;
    }

    /**
     * Gives a command to the game, one or more lines in order, as typed into the console. The game runs each on a later
     * frame, so what it prints comes then, in the console's lines after `fromLine`. In a Survival save it is refused
     * unless bConsoleInSurvival is on, which also allows the console there, as Cheat Terminal does.
     */
    ActionResult runCommand(const Params& params)
    {
        const auto lines = commandLines(params.getString("command"));
        if (lines.empty()) {
            return ActionResult::refused(g_strings.get("developer.console.empty"));
        }
        if (isSurvival()) {
            if (!cheat_tools_vr::g_config.consoleInSurvival) {
                return ActionResult::refused(g_strings.get("developer.console.survival"));
            }
            if (const auto setting = f4cf::f4vr::getIniSetting(CONSOLE_IN_SURVIVAL_SETTING); setting && !setting->GetBinary()) {
                logger::info("Survival save: {} set on for the session", CONSOLE_IN_SURVIVAL_SETTING);
                setting->SetBinary(true);
            }
        }

        std::uint64_t fromLine = 0;
        for (std::size_t i = 0; i < lines.size(); ++i) {
            logger::info("Console: run '{}'", lines[i]);
            const auto before = f4cf::f4vr::console::executeCommand(lines[i]);
            if (i == 0) {
                fromLine = before;
            }
        }

        auto result = ActionResult::done(lines.size() == 1 ? g_strings.format("developer.console.ranOne", lines.front()) : g_strings.format("developer.console.ran", lines.size()));
        result.data = { { "fromLine", static_cast<int>(fromLine) }, { "commands", static_cast<int>(lines.size()) }, { "capturing", f4cf::f4vr::console::isCapturing() } };
        return result;
    }
}

namespace cheat_tools_vr::areas::developer::console
{
    /**
     * Registers the console's action: a command given to the game as typed into the console, persistent, as what a
     * command changes is the game's. The game queues it, so a press may run it while the panel's frame is built.
     */
    void registerConsoleActions(ActionRegistry& registry)
    {
        registry.add({ .id = RUN_COMMAND, .actionClass = ActionClass::Persistent, .params = { { .name = "command", .type = ParamType::String } }, .run = runCommand });
    }
}
