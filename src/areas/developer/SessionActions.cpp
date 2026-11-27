#include "SessionActions.h"

#include <cmath>
#include <format>

#include "strings/Strings.h"

using cheat_tools_vr::strings::g_strings;

namespace
{
    using namespace cheat_tools_vr::actions;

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
}

namespace cheat_tools_vr::areas::developer
{
    /**
     * Registers Developer » Session's actions: Where am I, read-only, and the test switch, a temporary action that only
     * writes to the log, to try the panel's switches, the front page and Reset.
     */
    void registerSessionActions(ActionRegistry& registry)
    {
        registry.add({ .id = WHERE_AM_I, .actionClass = ActionClass::ReadOnly, .run = whereAmI });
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
