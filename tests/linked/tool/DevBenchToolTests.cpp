#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>

#include "../ui/TestPanel.h"
#include "strings/EmbeddedStrings.h"
#include "strings/Strings.h"
#include "tool/DevBenchTool.h"

using namespace cheats_tools;
using json = nlohmann::json;
using test_panel::drawFrames;
using test_panel::targetAt;

namespace
{
    /**
     * A registry with a switch and an action that takes a count, the panel over them, and the tool with a host that
     * opens while a game is "loaded".
     */
    struct TestSetup
    {
        test_panel::PanelContext context;
        actions::ActionRegistry registry;
        actions::SessionTracker tracker{ registry };
        ui::ToolPanel panel{ registry, tracker };
        tool::DevBenchTool tool{ registry, tracker, panel };
        bool switchOn = false;
        int added = 0;
        bool loaded = true;
        bool open = false;
        f4cf::f4vr::ConsoleLines consoleLines;
        bool capturing = false;
        std::string selected;
        // two items of Fallout4.esm, read only once a game is "loaded"
        items::ItemIndex itemIndex{ { { .name = "Fallout4.esm" } },
            { { .id = "aid.chems", .type = items::ItemType::Aid } },
            { { .formId = 0x00023736, .plugin = 0, .type = items::ItemType::Aid, .groups = 1, .name = "Stimpak" },
                { .formId = 0x0004F46A, .plugin = 0, .type = items::ItemType::Weapon, .name = "Laser Gun" } } };

        TestSetup()
        {
            strings::loadEmbeddedStrings();
            registry.add({ .id = "test.switch",
                .actionClass = actions::ActionClass::Temporary,
                .params = { { .name = "on", .type = actions::ParamType::Bool } },
                .run =
                    [this](const actions::Params& params) {
                        switchOn = params.getBool("on");
                        return actions::ActionResult::done(switchOn ? "On." : "Off.");
                    },
                .isOn =
                    [this] {
                        return switchOn;
                    },
                .turnOff =
                    [this] {
                        switchOn = false;
                        return actions::ActionResult::done("Off.");
                    } });
            registry.add({ .id = "test.add", .params = { { .name = "count", .type = actions::ParamType::Int, .defaultValue = 1 } }, .run = [this](const actions::Params& params) {
                              added += params.getInt("count");
                              auto result = actions::ActionResult::done("Added.");
                              result.data = { { "added", added } };
                              return result;
                          } });
            panel.setAreas({ { .id = "testing",
                .pages = { { .id = "switches", .rows = { { .actionId = "test.switch", .kind = ui::RowKind::Switch } } },
                    { .id = "actions", .rows = { { .actionId = "test.add" } } } } } });
            tool.setHost({ .isOpen =
                               [this] {
                                   return open;
                               },
                .isMinimized =
                    [] {
                        return false;
                    },
                .show =
                    [this] {
                        if (loaded && !open) {
                            open = true;
                            panel.reset();
                        }
                        return loaded;
                    },
                .close =
                    [this] {
                        open = false;
                    } });
            tool.setConsole({ .startCapture =
                                  [this] {
                                      capturing = true;
                                      return true;
                                  },
                .isCapturing =
                    [this] {
                        return capturing;
                    },
                .selectedReference =
                    [this] {
                        return selected;
                    },
                .lines = &consoleLines });
            tool.setItems({ .index =
                                [this] {
                                    return loaded ? &itemIndex : nullptr;
                                },
                .inventoryCount =
                    [](const std::uint32_t formId) {
                        return formId == 0x00023736 ? 3 : 0;
                    },
                .keywords =
                    [](std::uint32_t) {
                        return std::vector<std::string>{ "ObjectTypeStimpak" };
                    } });
        }
    };
}

TEST_CASE("DevBenchTool: actions lists every action with its class, params, page and on")
{
    TestSetup setup;
    setup.switchOn = true;

    const auto list = setup.tool.listActions()["actions"];
    REQUIRE(list.size() == 2);
    CHECK(list[0]["id"] == "test.switch");
    CHECK(list[0]["class"] == "temporary");
    CHECK(list[0]["page"] == "testing.switches");
    CHECK(list[0]["on"] == true);
    CHECK(list[1]["id"] == "test.add");
    CHECK(list[1]["params"][0]["default"] == 1);
    CHECK_FALSE(list[1].contains("on"));
}

TEST_CASE("DevBenchTool: run runs an action with its params, and the panel's help line tells the result")
{
    TestSetup setup;

    const auto answer = setup.tool.run({ { "id", "test.add" }, { "params", { { "count", 3 } } } });
    CHECK(answer["status"] == "done");
    CHECK(answer["message"] == "Added.");
    CHECK(answer["data"]["added"] == 3);
    CHECK(setup.added == 3);

    drawFrames(setup.panel, 2);
    CHECK(setup.panel.helpLine().text().find("Added.") != std::string::npos);
}

TEST_CASE("DevBenchTool: a refused run is a result, and a run without an id throws")
{
    TestSetup setup;

    CHECK(setup.tool.run({ { "id", "test.none" } })["status"] == "refused");
    CHECK(setup.tool.run({ { "id", "test.add" }, { "params", { { "count", "three" } } } })["status"] == "refused");
    CHECK(setup.tool.run({ { "id", "test.add" }, { "params", { { "colour", 1 } } } })["status"] == "refused");
    CHECK_THROWS_AS(setup.tool.run({ { "params", json::object() } }), std::invalid_argument);
    CHECK(setup.added == 0);
}

TEST_CASE("DevBenchTool: reset turns off what is on, and the state follows")
{
    TestSetup setup;
    setup.tool.run({ { "id", "test.switch" }, { "params", { { "on", true } } } });

    tool::ToolState state;
    setup.tool.captureState(state);
    CHECK(state.on == std::vector<std::string>{ "test.switch" });

    const auto answer = setup.tool.reset();
    CHECK(answer["status"] == "done");
    CHECK(answer["data"]["test.switch"] == true);
    CHECK_FALSE(setup.switchOn);

    tool::ToolState after;
    setup.tool.captureState(after);
    CHECK(after.on.empty());
    const auto stateJson = tool::DevBenchTool::stateToJson(after);
    CHECK(stateJson["lastResult"]["name"] == strings::g_strings.get("frontPage.resetAll"));
    CHECK(stateJson["lastResult"]["status"] == "done");
}

TEST_CASE("DevBenchTool: panel opens, shows a page and a search, and closes")
{
    TestSetup setup;

    CHECK_THROWS_AS(setup.tool.panel({ { "page", "testing.actions" } }), std::runtime_error);

    auto answer = setup.tool.panel({ { "open", true }, { "page", "testing.actions" } });
    CHECK(answer["open"] == true);
    CHECK(answer["page"] == "testing.actions");
    drawFrames(setup.panel, 2);
    CHECK(targetAt("row", "test.add"));

    CHECK(setup.tool.panel({ { "page", "testing" } })["page"] == "testing.switches");
    CHECK(setup.tool.panel({ { "page", "front" } })["page"] == "front");
    CHECK_THROWS_AS(setup.tool.panel({ { "page", "testing.nowhere" } }), std::invalid_argument);

    CHECK(setup.tool.panel({ { "search", "swi" } })["search"] == "swi");
    CHECK(setup.panel.searchQuery() == "swi");

    CHECK(setup.tool.panel({ { "open", false } })["open"] == false);
}

TEST_CASE("DevBenchTool: panel does not open before a game is loaded")
{
    TestSetup setup;
    setup.loaded = false;

    CHECK_THROWS_AS(setup.tool.panel({ { "open", true } }), std::runtime_error);
    CHECK_FALSE(setup.open);
}

TEST_CASE("DevBenchTool: console starts the capture and gives the lines after a number")
{
    TestSetup setup;
    setup.consoleLines.add("GetPos: X >> 2048.00\nGetPos: Y >> 512.00\n");

    const auto all = setup.tool.console(json::object());
    CHECK(setup.capturing);
    CHECK(all["capturing"] == true);
    REQUIRE(all["lines"].size() == 2);
    CHECK(all["lines"][0] == json{ { "n", 1 }, { "text", "GetPos: X >> 2048.00" } });
    CHECK(all["last"] == 2);

    setup.consoleLines.add("third\n");
    const auto after = setup.tool.console({ { "since", all["last"] } });
    REQUIRE(after["lines"].size() == 1);
    CHECK(after["lines"][0]["text"] == "third");
    CHECK_THROWS_AS(setup.tool.console({ { "since", -1 } }), std::invalid_argument);
}

TEST_CASE("DevBenchTool: the state has the console: capturing, its last line and the selected reference")
{
    TestSetup setup;
    setup.consoleLines.add("a\nb\n");
    setup.capturing = true;
    setup.selected = "Piper (0x0002F1F4)";

    tool::ToolState state;
    setup.tool.captureState(state);
    const auto console = tool::DevBenchTool::stateToJson(state)["console"];
    CHECK(console == json{ { "capturing", true }, { "lastLine", 2 }, { "selected", "Piper (0x0002F1F4)" } });
}

TEST_CASE("DevBenchTool: items lists the items of a source and a type that match a query")
{
    TestSetup setup;

    const auto all = setup.tool.items({});
    CHECK(all["total"] == 2);
    REQUIRE(all["items"].size() == 2);
    CHECK(all["items"][0]["name"] == "Laser Gun");
    CHECK(
        all["items"][1] == json{ { "name", "Stimpak" }, { "plugin", "Fallout4.esm" }, { "localId", "0x23736" }, { "type", "aid" }, { "groups", { "aid.chems" } }, { "have", 3 } });

    const auto chems = setup.tool.items({ { "type", "aid.chems" }, { "source", "fallout4.esm" }, { "keywords", true } });
    REQUIRE(chems["items"].size() == 1);
    CHECK(chems["items"][0]["keywords"] == json{ "ObjectTypeStimpak" });
    CHECK(setup.tool.items({ { "query", "las" } })["items"][0]["name"] == "Laser Gun");
    CHECK(setup.tool.items({ { "limit", 1 } })["items"].size() == 1);
    CHECK(setup.tool.items({ { "limit", 1 } })["total"] == 2);
}

TEST_CASE("DevBenchTool: items refuses an unknown source, type or limit, and items before a game is loaded")
{
    TestSetup setup;

    CHECK_THROWS_AS(setup.tool.items({ { "source", "Other.esp" } }), std::invalid_argument);
    CHECK_THROWS_AS(setup.tool.items({ { "type", "weapons.energy" } }), std::invalid_argument);
    CHECK_THROWS_AS(setup.tool.items({ { "limit", 0 } }), std::invalid_argument);
    setup.loaded = false;
    CHECK_THROWS_AS(setup.tool.items({}), std::runtime_error);
}

TEST_CASE("DevBenchTool: the state has the confirmation while it is open")
{
    TestSetup setup;
    setup.panel.ask("test.add", {});

    tool::ToolState state;
    setup.tool.captureState(state);
    const auto asked = tool::DevBenchTool::stateToJson(state)["confirmation"];
    CHECK(asked["action"] == "test.add");
    CHECK(asked["saveBlocked"] == false);

    setup.panel.dropConfirmation();
    tool::ToolState after;
    setup.tool.captureState(after);
    CHECK(tool::DevBenchTool::stateToJson(after)["confirmation"].is_null());
}

TEST_CASE("DevBenchTool: favorites lists the file's favorites, each with whether it can run and why not")
{
    TestSetup setup;
    CHECK(setup.tool.listFavorites() == json{ { "loaded", false } });

    setup.registry.setFormCheck([](const actions::FormRef& form) {
        return form.plugin == "DLCCoast.esm" ? std::string("DLCCoast.esm is not loaded.") : std::string();
    });
    setup.tool.setFavorites([] {
        return favorites::FavoritesRead{ .favorites = { { .action = "test.add", .params = { { "count", 5 } }, .name = "Add 5", .kept = "2026-12-01T10:00:00" },
                                             { .action = "test.gone", .name = "Gone" } },
            .skipped = 1 };
    });

    const auto listed = setup.tool.listFavorites();

    CHECK(listed["skipped"] == 1);
    CHECK_FALSE(listed.contains("error"));
    REQUIRE(listed["favorites"].size() == 2);
    const auto& first = listed["favorites"][0];
    CHECK(first["favorite"] == 1);
    CHECK(first["action"] == "test.add");
    CHECK(first["params"] == json{ { "count", 5 } });
    CHECK(first["name"] == "Add 5");
    CHECK(first["kept"] == "2026-12-01T10:00:00");
    CHECK(first["canRun"] == true);
    CHECK(first["why"].is_null());
    CHECK(listed["favorites"][1]["canRun"] == false);
    CHECK(listed["favorites"][1]["why"] == "There is no action test.gone in this version of the mod.");
}

TEST_CASE("DevBenchTool: the state has the last action, with its parameters and result")
{
    TestSetup setup;
    setup.registry.add({ .id = "test.give",
        .actionClass = actions::ActionClass::Persistent,
        .params = { { .name = "count", .type = actions::ParamType::Int, .defaultValue = 1 } },
        .run = [](const actions::Params&) {
            return actions::ActionResult::done("Given.");
        } });

    tool::ToolState before;
    setup.tool.captureState(before);
    CHECK(tool::DevBenchTool::stateToJson(before)["lastAction"].is_null());

    setup.tool.run({ { "id", "test.give" }, { "params", { { "count", 5 } } } });
    tool::ToolState state;
    setup.tool.captureState(state);
    const auto last = tool::DevBenchTool::stateToJson(state)["lastAction"];
    CHECK(last["action"] == "test.give");
    CHECK(last["params"]["count"] == 5);
    CHECK(last["result"]["status"] == "done");
    CHECK(last["result"]["message"] == "Given.");
}
