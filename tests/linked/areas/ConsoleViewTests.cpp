#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "../ui/TestPanel.h"
#include "areas/developer/console/ConsoleView.h"
#include "strings/EmbeddedStrings.h"
#include "strings/Strings.h"

using namespace cheat_tools_vr;
using areas::developer::console::ConsoleView;
using test_panel::drawFrames;
using test_panel::pressTarget;
using test_panel::targetAt;

namespace
{
    constexpr std::string_view BUTTON = "button";

    /**
     * The panel with Developer » Console only, its view over a console that echoes each command and refuses "bad".
     */
    struct TestSetup
    {
        test_panel::PanelContext context;
        actions::ActionRegistry registry;
        actions::SessionTracker tracker{ registry };
        ui::ToolPanel panel{ registry, tracker };
        f4cf::f4vr::ConsoleLines lines;
        std::vector<std::string> ran;
        std::shared_ptr<ConsoleView> view;

        TestSetup()
        {
            strings::loadEmbeddedStrings();
            view = std::make_shared<ConsoleView>(areas::developer::console::ConsoleViewHost{ .startCapture =
                                                                                                 [] {
                                                                                                     return true;
                                                                                                 },
                .selectedReference =
                    [] {
                        return std::string("Piper (0x0002F1F4)");
                    },
                .run =
                    [this](const std::string& command) {
                        if (command == "bad") {
                            return actions::ActionResult::refused("Not run: refused.");
                        }
                        ran.push_back(command);
                        lines.add(command + "\n");
                        return actions::ActionResult::done("Ran " + command + ".");
                    },
                .lines = &lines });
            panel.setAreas({ { .id = "developer", .pages = { { .id = "console", .view = view } } } });
            panel.openPage(0, 0);
            drawFrames(panel, 2);
        }
    };
}

TEST_CASE("ConsoleView: the page has its command line and its buttons")
{
    TestSetup setup;

    CHECK(targetAt("row", "console.commandLine"));
    CHECK(targetAt(BUTTON, strings::g_strings.get("console.earlier")));
    CHECK(targetAt(BUTTON, strings::g_strings.get("console.later")));
    CHECK(targetAt(BUTTON, strings::g_strings.get("console.run")));
}

TEST_CASE("ConsoleView: Run runs the command line, keeps it in the history and empties the line")
{
    TestSetup setup;
    setup.view->setCommandLine("tgm");
    drawFrames(setup.panel, 1);

    pressTarget(setup.panel, BUTTON, strings::g_strings.get("console.run"));
    CHECK(setup.ran == std::vector<std::string>{ "tgm" });
    CHECK(setup.view->commandLine().empty());
    CHECK(setup.view->history().commands() == std::vector<std::string>{ "tgm" });
}

TEST_CASE("ConsoleView: Earlier and Later recall the history")
{
    TestSetup setup;
    for (const auto* command : { "tgm", "tcl" }) {
        setup.view->setCommandLine(command);
        setup.view->runCommandLine();
    }
    drawFrames(setup.panel, 1);

    pressTarget(setup.panel, BUTTON, strings::g_strings.get("console.earlier"));
    CHECK(setup.view->commandLine() == "tcl");
    pressTarget(setup.panel, BUTTON, strings::g_strings.get("console.earlier"));
    CHECK(setup.view->commandLine() == "tgm");
    pressTarget(setup.panel, BUTTON, strings::g_strings.get("console.later"));
    CHECK(setup.view->commandLine() == "tcl");
}

TEST_CASE("ConsoleView: a refused command is not run, and is still kept in the history")
{
    TestSetup setup;
    setup.view->setCommandLine("bad");
    setup.view->runCommandLine();

    CHECK(setup.ran.empty());
    CHECK(setup.view->history().commands() == std::vector<std::string>{ "bad" });
    CHECK(setup.view->following());
}

TEST_CASE("ConsoleView: a shortcut picked from the list runs its commands, and the list shows none picked")
{
    TestSetup setup;
    const auto file = std::filesystem::temp_directory_path() / "CheatToolsVR_ConsoleViewTests_shortcuts.toml";
    std::ofstream(file) << "[[shortcut]]\nname = \"Setup\"\ncommands = [\"tgm\", \"tcl\"]\n";
    auto host = areas::developer::console::ConsoleViewHost{ .startCapture =
                                                                [] {
                                                                    return true;
                                                                },
        .selectedReference =
            [] {
                return std::string();
            },
        .run =
            [&setup](const std::string& command) {
                setup.ran.push_back(command);
                return actions::ActionResult::done("Ran.");
            },
        .lines = &setup.lines,
        .shortcutsFile = file };
    setup.view = std::make_shared<ConsoleView>(std::move(host));
    setup.panel.setAreas({ { .id = "developer", .pages = { { .id = "console", .view = setup.view } } } });
    drawFrames(setup.panel, 2);

    pressTarget(setup.panel, "row", "console.shortcuts");
    pressTarget(setup.panel, "option", "Setup");
    CHECK(setup.ran == std::vector<std::string>{ "tgm\ntcl" });
    CHECK(setup.view->history().commands().empty());
    std::filesystem::remove(file);
}
