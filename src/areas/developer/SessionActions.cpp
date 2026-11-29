#include "SessionActions.h"

#include <cmath>
#include <ctime>
#include <format>

#include "SaveNames.h"
#include "f4vr/Console.h"
#include "strings/Strings.h"

using cheats_tools::strings::g_strings;

namespace
{
    using namespace cheats_tools::actions;

    // the test switch's state: the DLL holds it, as a cheat it holds on, and nothing of the game changes
    bool g_testSwitchOn = false;

    /**
     * A form's name as the player sees it, else its form ID, so a result never has an empty name. Cells and worldspaces
     * have their name as a TESFullName base, read without the game's sparse name map.
     */
    std::string formLabel(const RE::TESForm* form)
    {
        if (const auto name = RE::TESFullName::GetFullName(*form); !name.empty()) {
            return std::string(name);
        }
        return std::format("0x{:08X}", form->GetFormID());
    }

    /**
     * Where the player is and when: the cell, the worldspace of an exterior cell, the position, and the game's hour and
     * days passed. Read as devbench's `inspect scene` reads them on Fallout 4 VR (Modding-Reference: devbench
     * Tools_Fallout4.cpp, SceneSnapshot): the player's parentCell, the cell's worldSpace, which shares a union with
     * tempDataOffset and is a pointer only for an exterior cell, and Calendar::GetSingleton's gameHour and
     * gameDaysPassed globals.
     */
    ActionResult whereAmI(const Params&)
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        const auto cell = player ? player->GetParentCell() : nullptr;
        if (!cell) {
            return ActionResult::refused(g_strings.get("developer.whereAmI.noCell"));
        }
        const auto pos = player->GetPosition();
        const auto cellName = formLabel(cell);
        const bool interior = cell->IsInterior();
        const auto worldspace = !interior && cell->worldSpace ? formLabel(cell->worldSpace) : std::string();

        float hour = 0.0f;
        float daysPassed = 0.0f;
        if (const auto calendar = RE::Calendar::GetSingleton()) {
            hour = calendar->gameHour ? calendar->gameHour->value : 0.0f;
            daysPassed = calendar->gameDaysPassed ? calendar->gameDaysPassed->value : 0.0f;
        }
        const int minutes = static_cast<int>(std::floor(hour * 60.0f));
        const auto time = std::format("{:02}:{:02}", (minutes / 60) % 24, minutes % 60);

        auto result = ActionResult::done(interior ? g_strings.format("developer.whereAmI.interior", cellName, pos.x, pos.y, pos.z, time, daysPassed)
                                                  : g_strings.format("developer.whereAmI.exterior", cellName, worldspace, pos.x, pos.y, pos.z, time, daysPassed));
        result.data = { { "cell", cellName },
            { "cellFormId", std::format("0x{:08X}", cell->GetFormID()) },
            { "interior", interior },
            { "worldspace", worldspace },
            { "x", pos.x },
            { "y", pos.y },
            { "z", pos.z },
            { "gameHour", hour },
            { "daysPassed", daysPassed } };
        return result;
    }

    /**
     * A name after a prefix and the computer's time of day, as the save's names have it.
     */
    std::string timedName(const std::string& prefix)
    {
        const auto now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        return cheats_tools::areas::developer::timedSaveName(prefix, local.tm_hour, local.tm_min, local.tm_sec);
    }

    /**
     * Makes a named save with the console's `save "<name>"` (f4sevr's own SaveGame is not used, as its VR address and
     * signature are not verified). The game saves on a later frame, so the result is pending until F4SE says a save of
     * that name is done. With no name, "Cheats and Tools" and the time. Refused in a Survival save, which saves only in
     * a bed.
     */
    ActionResult saveGame(const Params& params)
    {
        if (cheats_tools::areas::developer::isSurvival()) {
            return ActionResult::refused(g_strings.get("session.save.survival"));
        }
        const auto& given = params.getString("name");
        const auto name = cheats_tools::areas::developer::cleanSaveName(given.empty() ? timedName(g_strings.get("session.save.defaultName")) : given);
        if (name.empty()) {
            return ActionResult::refused(g_strings.get("session.save.noName"));
        }
        logger::info("Session: save '{}'", name);
        f4cf::f4vr::console::executeCommand(std::format("save \"{}\"", name));

        auto result = ActionResult::pending(g_strings.format("session.save.saving", name), name, [name] {
            auto saved = ActionResult::done(g_strings.format("session.save.saved", name));
            saved.data = { { "save", name } };
            return saved;
        });
        result.data = { { "save", name } };
        return result;
    }

    /**
     * The name of the save Save first makes before an action: "Before", the action's name in the panel and the time.
     */
    std::string saveFirstName(const Action& action)
    {
        const auto key = "action." + action.id;
        return timedName(g_strings.format("session.save.before", g_strings.has(key) ? g_strings.get(key) : action.id));
    }
}

namespace cheats_tools::areas::developer
{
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
     * Registers Developer » Session's actions: Where am I, read-only; Save, persistent, which is also the save the
     * registry's Save first makes; and the test switch, a temporary action that only writes to the log, to try the
     * panel's switches, the front page and Reset.
     */
    void registerSessionActions(ActionRegistry& registry)
    {
        registry.add({ .id = WHERE_AM_I, .actionClass = ActionClass::ReadOnly, .run = whereAmI });
        registry.add({ .id = SAVE,
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "name", .type = ParamType::String, .defaultValue = Value(std::string()) } },
            .run = saveGame,
            .awaitsSave = true });
        registry.setSaveFirst({ .saveAction = SAVE, .saveName = saveFirstName });
        registry.add({ .id = TEST_SWITCH,
            .actionClass = ActionClass::Temporary,
            .params = { { .name = "on", .type = ParamType::Bool } },
            .run =
                [](const Params& params) {
                    g_testSwitchOn = params.getBool("on");
                    logger::info("Test switch: {}", g_testSwitchOn ? "on" : "off");
                    return ActionResult::done(g_strings.get(g_testSwitchOn ? "developer.testSwitch.on" : "developer.testSwitch.off"));
                },
            .isOn =
                [] {
                    return g_testSwitchOn;
                },
            .turnOff =
                [] {
                    g_testSwitchOn = false;
                    logger::info("Test switch: off by Reset");
                    return ActionResult::done(g_strings.get("developer.testSwitch.off"));
                } });
    }
}
