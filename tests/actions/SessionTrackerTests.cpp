#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>

#include "actions/SessionTracker.h"

using namespace cheat_tools_vr::actions;

namespace
{
    /**
     * A switch as the game would hold it: run with `on` sets it, turnOff clears it.
     */
    struct Switch
    {
        bool on = false;

        Action action(std::string id)
        {
            return { .id = std::move(id),
                .actionClass = ActionClass::Temporary,
                .params = { { .name = "on", .type = ParamType::Bool } },
                .run =
                    [this](const Params& params) {
                        on = params.getBool("on");
                        return ActionResult::done(on ? "On." : "Off.");
                    },
                .isOn =
                    [this] {
                        return on;
                    },
                .turnOff =
                    [this] {
                        on = false;
                        return ActionResult::done("Off.");
                    } };
        }
    };

    std::vector<std::string> ids(const std::vector<const Action*>& actions)
    {
        std::vector<std::string> list;
        for (const auto action : actions) {
            list.push_back(action->id);
        }
        return list;
    }
}

TEST_CASE("SessionTracker: lists the temporary actions the mod turned on, in that order")
{
    ActionRegistry registry;
    SessionTracker tracker(registry);
    Switch godMode, noClip;
    registry.add(godMode.action("player.godMode"));
    registry.add(noClip.action("player.noClip"));

    registry.run("player.noClip", { { "on", true } });
    registry.run("player.godMode", { { "on", true } });
    registry.run("player.noClip", { { "on", true } });

    CHECK(ids(tracker.onActions()) == std::vector<std::string>{ "player.noClip", "player.godMode" });

    registry.run("player.noClip", { { "on", false } });

    CHECK(ids(tracker.onActions()) == std::vector<std::string>{ "player.godMode" });
}

TEST_CASE("SessionTracker: only the mod's own runs, and only those done")
{
    ActionRegistry registry;
    SessionTracker tracker(registry);
    Switch byConsole, refused;
    registry.add(byConsole.action("player.godMode"));
    auto action = refused.action("player.immortal");
    action.run = [&refused](const Params&) {
        refused.on = true;
        return ActionResult::refused("Not turned on.");
    };
    registry.add(std::move(action));

    byConsole.on = true;
    registry.run("player.immortal", { { "on", true } });

    CHECK(tracker.onActions().empty());
}

TEST_CASE("SessionTracker: one turned off by other means is no longer listed")
{
    ActionRegistry registry;
    SessionTracker tracker(registry);
    Switch godMode;
    registry.add(godMode.action("player.godMode"));
    registry.run("player.godMode", { { "on", true } });

    godMode.on = false;

    CHECK(tracker.onActions().empty());
}

TEST_CASE("SessionTracker: Reset all turns each off, and keeps one that stays on")
{
    ActionRegistry registry;
    SessionTracker tracker(registry);
    Switch godMode, stuck;
    registry.add(godMode.action("player.godMode"));
    auto action = stuck.action("player.stuck");
    action.turnOff = []() -> ActionResult {
        throw std::runtime_error("held by the game");
    };
    registry.add(std::move(action));
    registry.run("player.godMode", { { "on", true } });
    registry.run("player.stuck", { { "on", true } });

    const auto entries = tracker.resetAll();

    REQUIRE(entries.size() == 2);
    CHECK(entries[0].id == "player.godMode");
    CHECK(entries[0].result.isDone());
    CHECK(entries[1].result.status == ResultStatus::Failed);
    CHECK_FALSE(godMode.on);
    CHECK(ids(tracker.onActions()) == std::vector<std::string>{ "player.stuck" });
}

TEST_CASE("SessionTracker: turns off one action, and refuses one that is not on")
{
    ActionRegistry registry;
    SessionTracker tracker(registry);
    Switch godMode, noClip;
    registry.add(godMode.action("player.godMode"));
    registry.add(noClip.action("player.noClip"));
    registry.run("player.godMode", { { "on", true } });
    registry.run("player.noClip", { { "on", true } });

    CHECK(tracker.turnOff("player.godMode").isDone());
    CHECK_FALSE(godMode.on);
    CHECK(ids(tracker.onActions()) == std::vector<std::string>{ "player.noClip" });
    CHECK(tracker.turnOff("player.godMode").status == ResultStatus::Refused);
    CHECK(tracker.turnOff("player.none").status == ResultStatus::Refused);
}

TEST_CASE("SessionTracker: the end of the session forgets what was on")
{
    ActionRegistry registry;
    SessionTracker tracker(registry);
    Switch godMode;
    registry.add(godMode.action("player.godMode"));
    registry.run("player.godMode", { { "on", true } });

    tracker.clear();

    CHECK(tracker.onActions().empty());
    CHECK(tracker.resetAll().empty());
}
