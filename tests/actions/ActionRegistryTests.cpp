#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <format>
#include <stdexcept>
#include <string>
#include <vector>

#include "actions/ActionRegistry.h"

using namespace cheat_tools_vr::actions;

namespace
{
    /**
     * An action that takes an amount (whole number, default 1), a scale (number, required) and gives both back.
     */
    Action amountAction(std::string id = "test.amount")
    {
        return { .id = std::move(id),
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "amount", .type = ParamType::Int, .defaultValue = Value(1) }, { .name = "scale", .type = ParamType::Float } },
            .run = [](const Params& params) {
                auto result = ActionResult::done("Added.");
                result.data = { { "amount", params.getInt("amount") }, { "scale", params.getFloat("scale") } };
                return result;
            } };
    }
}

TEST_CASE("ActionRegistry: runs an action with its parameters, the defaults filled in")
{
    ActionRegistry registry;
    registry.add(amountAction());

    const auto result = registry.run("test.amount", { { "scale", 2.5f } });

    REQUIRE(result.isDone());
    CHECK(result.message == "Added.");
    REQUIRE(result.data.size() == 2);
    CHECK(std::get<int>(result.data[0].second) == 1);
    CHECK_THAT(std::get<float>(result.data[1].second), Catch::Matchers::WithinAbs(2.5f, 0.0001f));
}

TEST_CASE("ActionRegistry: a whole number is taken for a float parameter")
{
    ActionRegistry registry;
    registry.add(amountAction());

    const auto result = registry.run("test.amount", { { "scale", 3 } });

    REQUIRE(result.isDone());
    CHECK_THAT(std::get<float>(result.data[1].second), Catch::Matchers::WithinAbs(3.0f, 0.0001f));
}

TEST_CASE("ActionRegistry: refuses an unknown action or a bad parameter before the handler")
{
    ActionRegistry registry;
    int runs = 0;
    auto action = amountAction();
    action.run = [&runs](const Params&) {
        ++runs;
        return ActionResult::done("");
    };
    registry.add(std::move(action));

    CHECK(registry.run("test.none").status == ResultStatus::Refused);
    CHECK(registry.run("test.amount").status == ResultStatus::Refused);
    CHECK(registry.run("test.amount", { { "scale", 1.0f }, { "amont", 2 } }).status == ResultStatus::Refused);
    CHECK(registry.run("test.amount", { { "scale", 1.0f }, { "amount", 2.0f } }).status == ResultStatus::Refused);
    CHECK(registry.run("test.amount", { { "scale", std::string("big") } }).status == ResultStatus::Refused);
    CHECK(runs == 0);
}

TEST_CASE("ActionRegistry: a handler that throws has failed, and the listeners hear of it")
{
    ActionRegistry registry;
    auto action = amountAction();
    action.run = [](const Params&) -> ActionResult {
        throw std::runtime_error("no player");
    };
    registry.add(std::move(action));
    ResultStatus heard = ResultStatus::Done;
    registry.addRunListener([&heard](const Action&, const Params&, const ActionResult& result) {
        heard = result.status;
    });

    const auto result = registry.run("test.amount", { { "scale", 1.0f } });

    CHECK(result.status == ResultStatus::Failed);
    CHECK(result.message == "Failed: no player");
    CHECK(heard == ResultStatus::Failed);
}

TEST_CASE("ActionRegistry: listeners hear each run that reaches a handler, with its parameters")
{
    ActionRegistry registry;
    registry.add(amountAction());
    std::vector<std::string> heard;
    registry.addRunListener([&heard](const Action& action, const Params& params, const ActionResult&) {
        heard.push_back(std::format("{} {}", action.id, params.getInt("amount")));
    });

    registry.run("test.amount", { { "scale", 1.0f }, { "amount", 5 } });
    registry.run("test.amount");

    CHECK(heard == std::vector<std::string>{ "test.amount 5" });
}

TEST_CASE("ActionRegistry: lists the actions in the order registered")
{
    ActionRegistry registry;
    registry.add(amountAction("b.second"));
    registry.add(amountAction("a.first"));

    const auto actions = registry.actions();

    REQUIRE(actions.size() == 2);
    CHECK(actions[0]->id == "b.second");
    CHECK(actions[1]->id == "a.first");
    CHECK(registry.find("a.first") == actions[1]);
    CHECK(registry.find("c.none") == nullptr);
}

TEST_CASE("ActionRegistry: a bad definition throws")
{
    ActionRegistry registry;
    registry.add(amountAction());

    CHECK_THROWS_AS(registry.add(amountAction()), std::invalid_argument);
    CHECK_THROWS_AS(registry.add(Action{ .id = "",
                        .run =
                            [](const Params&) {
                                return ActionResult::done("");
                            } }),
        std::invalid_argument);
    CHECK_THROWS_AS(registry.add(Action{ .id = "test.noHandler" }), std::invalid_argument);
    CHECK_THROWS_AS(registry.add(Action{ .id = "test.temporary",
                        .actionClass = ActionClass::Temporary,
                        .run =
                            [](const Params&) {
                                return ActionResult::done("");
                            } }),
        std::invalid_argument);

    auto twice = amountAction("test.twice");
    twice.params.push_back({ .name = "amount", .type = ParamType::Int });
    CHECK_THROWS_AS(registry.add(std::move(twice)), std::invalid_argument);

    auto badDefault = amountAction("test.badDefault");
    badDefault.params[0].defaultValue = Value(1.0f);
    CHECK_THROWS_AS(registry.add(std::move(badDefault)), std::invalid_argument);
}
