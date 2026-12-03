#include "DeveloperModule.h"

#include "Config.h"
#include "SessionActions.h"
#include "console/ConsoleActions.h"
#include "console/GameConsole.h"
#include "f4vr/Console.h"

namespace cheats_tools::areas::developer
{
    /**
     * Registers the area's actions, and makes the Console page's view over the game's console, its history and shortcuts
     * in files of the mod's folder.
     */
    DeveloperModule::DeveloperModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerSessionActions(context.registry, context.tracker);
        console::registerConsoleActions(context.registry);
        _consoleView = std::make_shared<console::ConsoleView>(console::ConsoleViewHost{ .startCapture =
                                                                                            [] {
                                                                                                return f4vr::console::startCapture();
                                                                                            },
            .selectedReference =
                [] {
                    return console::selectedReference();
                },
            .run =
                [this](const std::string& command) {
                    auto result = _context.registry.run(console::RUN_COMMAND, { { "command", command } });
                    _context.panel.showResult(console::RUN_COMMAND, result);
                    return result;
                },
            .lines = &f4vr::console::lines(),
            .historyFile = std::filesystem::path(BASE_MOD_PATH) / "ConsoleHistory.txt",
            .shortcutsFile = std::filesystem::path(BASE_MOD_PATH) / "ConsoleShortcuts.toml" });
    }

    /**
     * Developer: Session, Where am I and Save, and the test switch while the config shows it; then Console, its view.
     */
    ui::Area DeveloperModule::panelArea() const
    {
        std::vector<ui::PageRow> sessionRows{ { .actionId = WHERE_AM_I }, { .actionId = SAVE } };
        if (g_config.showTestSwitch) {
            sessionRows.push_back({ .actionId = TEST_SWITCH, .kind = ui::RowKind::Switch });
        }
        return { .id = "developer", .pages = { { .id = "session", .rows = std::move(sessionRows) }, { .id = "console", .view = _consoleView } } };
    }
}
