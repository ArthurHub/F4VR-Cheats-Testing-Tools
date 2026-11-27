#include <catch2/catch_test_macros.hpp>

#include <string>

#include "TestPanel.h"
#include "strings/EmbeddedStrings.h"
#include "strings/Strings.h"
#include "ui/ToolPanel.h"

using namespace cheat_tools_vr;
using test_panel::drawFrames;
using test_panel::pointAt;
using test_panel::pressTarget;
using test_panel::targetAt;

namespace
{
    constexpr std::string_view ROW = "row";

    /**
     * A registry with a switch and an action, and the panel over it with two areas: Testing with a page of each, and
     * Developer with one page of the action.
     */
    struct TestSetup
    {
        test_panel::PanelContext context;
        actions::ActionRegistry registry;
        actions::SessionTracker tracker{ registry };
        ui::ToolPanel panel{ registry, tracker };
        bool switchOn = false;
        int pings = 0;
        int minimized = 0;
        int closed = 0;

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
            registry.add({ .id = "test.ping", .run = [this](const actions::Params&) {
                              ++pings;
                              return actions::ActionResult::done("Pinged.");
                          } });
            panel.setAreas({ { .id = "testing",
                                 .pages = { { .id = "switches", .rows = { { .actionId = "test.switch", .kind = ui::RowKind::Switch } } },
                                     { .id = "actions", .rows = { { .actionId = "test.ping" }, { .actionId = "test.missing" } } } } },
                { .id = "developer", .pages = { { .id = "session", .rows = { { .actionId = "test.ping" } } } } } });
            panel.setActions({ .minimize =
                                   [this] {
                                       ++minimized;
                                   },
                .close =
                    [this] {
                        ++closed;
                    } });
            drawFrames(panel, 2);
        }
    };
}

TEST_CASE("ToolPanel: opens on the front page, which says nothing is on")
{
    TestSetup setup;

    CHECK(setup.panel.selection().isFrontPage());
    CHECK(setup.panel.helpLine().text() == strings::g_strings.get("panel.idle"));
    CHECK(targetAt("crumb", "CHEATS AND TESTING"));
    CHECK(targetAt(ROW, "frontPage.resetAll"));
    CHECK_FALSE(targetAt(ROW, "test.switch"));
}

TEST_CASE("ToolPanel: an area opens its first page, and a page row its page")
{
    TestSetup setup;

    CHECK(pressTarget(setup.panel, "area", "testing"));
    CHECK(setup.panel.selection() == ui::Selection{ .area = 0, .page = 0 });
    CHECK(targetAt(ROW, "test.switch"));

    CHECK(pressTarget(setup.panel, "page", "testing.actions"));
    CHECK(setup.panel.selection() == ui::Selection{ .area = 0, .page = 1 });
    CHECK(targetAt(ROW, "test.ping"));
    // a row whose action is not registered is left out
    CHECK_FALSE(targetAt(ROW, "test.missing"));
}

TEST_CASE("ToolPanel: an action row runs its action, and the help line tells its result")
{
    TestSetup setup;
    setup.panel.openPage(1, 0);
    drawFrames(setup.panel, 2);

    CHECK(pressTarget(setup.panel, ROW, "test.ping"));
    pointAt(setup.panel, ROW, "test.ping");

    CHECK(setup.pings == 1);
    CHECK(setup.panel.helpLine().text().find("Pinged.") != std::string::npos);
}

TEST_CASE("ToolPanel: a switch turned on is listed on the front page, and Turn off turns it off")
{
    TestSetup setup;
    setup.panel.openPage(0, 0);
    drawFrames(setup.panel, 2);

    CHECK(pressTarget(setup.panel, ROW, "test.switch"));
    CHECK(setup.switchOn);

    CHECK(pressTarget(setup.panel, "crumb", "CHEATS AND TESTING"));
    CHECK(setup.panel.selection().isFrontPage());
    REQUIRE(targetAt(ROW, "test.switch"));

    CHECK(pressTarget(setup.panel, ROW, "test.switch"));
    CHECK_FALSE(setup.switchOn);
    CHECK(setup.tracker.onActions().empty());
}

TEST_CASE("ToolPanel: Reset all turns off what is on")
{
    TestSetup setup;
    setup.registry.run("test.switch", { { "on", true } });
    drawFrames(setup.panel, 2);

    CHECK(pressTarget(setup.panel, ROW, "frontPage.resetAll"));

    CHECK_FALSE(setup.switchOn);
    CHECK(setup.panel.helpLine().text().find(strings::g_strings.format("frontPage.resetDone", 1)) != std::string::npos);
}

TEST_CASE("ToolPanel: Back steps to the area's first page, then the front page, then asks to close")
{
    TestSetup setup;
    setup.panel.openPage(0, 1);

    CHECK(setup.panel.back());
    CHECK(setup.panel.selection() == ui::Selection{ .area = 0, .page = 0 });
    CHECK(setup.panel.back());
    CHECK(setup.panel.selection().isFrontPage());
    CHECK_FALSE(setup.panel.back());
}

TEST_CASE("ToolPanel: Minimize and Close call the host's after the frame")
{
    TestSetup setup;

    CHECK(pressTarget(setup.panel, "titleButton", "Minimize"));
    CHECK(setup.minimized == 1);
    CHECK(pressTarget(setup.panel, "titleButton", "Close"));
    CHECK(setup.closed == 1);
}

TEST_CASE("ToolPanel: the search keeps the pages with a match, and the open page its rows that match")
{
    TestSetup setup;
    // the strings have no names for the test's actions: a row's name is its key
    setup.panel.setSearchQuery("ping");
    drawFrames(setup.panel, 2);

    CHECK(targetAt("page", "testing.actions"));
    CHECK_FALSE(targetAt("page", "testing.switches"));
    CHECK(targetAt("area", "developer"));

    CHECK(pressTarget(setup.panel, "page", "testing.actions"));
    CHECK(targetAt(ROW, "test.ping"));
    CHECK(targetAt("crumb", "$page.testing.actions"));
}

TEST_CASE("ToolPanel: a page found by the search shows only its rows that match")
{
    TestSetup setup;
    setup.panel.setAreas({ { .id = "testing",
        .pages = { { .id = "both", .rows = { { .actionId = "test.switch", .kind = ui::RowKind::Switch }, { .actionId = "test.ping" } } }, { .id = "other" } } } });
    setup.panel.openPage(0, 0);
    setup.panel.setSearchQuery("switch");
    drawFrames(setup.panel, 2);

    CHECK(targetAt(ROW, "test.switch"));
    CHECK_FALSE(targetAt(ROW, "test.ping"));
}

TEST_CASE("ToolPanel: Back empties the search first, and the page is whole again")
{
    TestSetup setup;
    setup.panel.setAreas({ { .id = "testing",
        .pages = { { .id = "both", .rows = { { .actionId = "test.switch", .kind = ui::RowKind::Switch }, { .actionId = "test.ping" } } }, { .id = "other" } } } });
    setup.panel.openPage(0, 0);
    setup.panel.setSearchQuery("switch");
    drawFrames(setup.panel, 2);

    CHECK(setup.panel.back());
    drawFrames(setup.panel, 2);

    CHECK(setup.panel.selection() == ui::Selection{ .area = 0, .page = 0 });
    CHECK(targetAt(ROW, "test.ping"));
    CHECK(targetAt("page", "testing.other"));
}

TEST_CASE("ToolPanel: a search that matches nothing leaves the area list empty")
{
    TestSetup setup;
    setup.panel.setSearchQuery("nothing here");
    drawFrames(setup.panel, 2);

    CHECK_FALSE(targetAt("area", "testing"));
    CHECK_FALSE(targetAt("area", "developer"));
    CHECK(setup.panel.selection().isFrontPage());
}
