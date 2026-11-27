#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "tool/ActionJson.h"

using namespace cheat_tools_vr;
using json = nlohmann::json;

TEST_CASE("ActionJson: values come from JSON by their JSON type")
{
    CHECK(std::get<bool>(tool::valueFromJson(json(true))));
    CHECK(std::get<int>(tool::valueFromJson(json(42))) == 42);
    CHECK(std::get<int>(tool::valueFromJson(json(-3))) == -3);
    CHECK(std::holds_alternative<float>(tool::valueFromJson(json(1.5))));
    CHECK(std::get<std::string>(tool::valueFromJson(json("text"))) == "text");

    const auto byNumber = std::get<actions::FormRef>(tool::valueFromJson(json{ { "plugin", "Fallout4.esm" }, { "localId", 2048 } }));
    CHECK(byNumber.plugin == "Fallout4.esm");
    CHECK(byNumber.localId == 0x800);
    const auto byHex = std::get<actions::FormRef>(tool::valueFromJson(json{ { "plugin", "DLCRobot.esm" }, { "localId", "0x1A2" } }));
    CHECK(byHex.localId == 0x1A2);
}

TEST_CASE("ActionJson: what is no value throws")
{
    CHECK_THROWS_AS(tool::valueFromJson(json(nullptr)), std::invalid_argument);
    CHECK_THROWS_AS(tool::valueFromJson(json::array({ 1, 2 })), std::invalid_argument);
    CHECK_THROWS_AS(tool::valueFromJson(json{ { "plugin", "Fallout4.esm" } }), std::invalid_argument);
    CHECK_THROWS_AS(tool::valueFromJson(json{ { "plugin", "Fallout4.esm" }, { "localId", "zz" } }), std::invalid_argument);
    CHECK_THROWS_AS(tool::valueFromJson(json(5000000000LL)), std::invalid_argument);
}

TEST_CASE("ActionJson: params are an object of name and value, or none")
{
    CHECK(tool::paramsFromJson(json()).empty());
    const auto params = tool::paramsFromJson(json{ { "on", true }, { "count", 3 } });
    CHECK(std::get<bool>(params.at("on")));
    CHECK(std::get<int>(params.at("count")) == 3);
    CHECK_THROWS_AS(tool::paramsFromJson(json::array()), std::invalid_argument);
    CHECK_THROWS_AS(tool::paramsFromJson(json{ { "on", nullptr } }), std::invalid_argument);
}

TEST_CASE("ActionJson: an action and a result as devbench answers them")
{
    const actions::Action action{ .id = "test.add",
        .actionClass = actions::ActionClass::Restorable,
        .params = { { .name = "count", .type = actions::ParamType::Int, .defaultValue = 1 }, { .name = "item", .type = actions::ParamType::Form } },
        .run = [](const actions::Params&) {
            return actions::ActionResult::done("Added.");
        } };
    const auto listed = tool::toJson(action);
    CHECK(listed["id"] == "test.add");
    CHECK(listed["class"] == "restorable");
    REQUIRE(listed["params"].size() == 2);
    CHECK(listed["params"][0] == json{ { "name", "count" }, { "type", "int" }, { "default", 1 } });
    CHECK(listed["params"][1] == json{ { "name", "item" }, { "type", "form" } });

    auto result = actions::ActionResult::refused("Not run.");
    result.data = { { "count", 2 }, { "item", actions::FormRef{ .plugin = "Fallout4.esm", .localId = 0x800 } } };
    const auto answered = tool::toJson(result);
    CHECK(answered["status"] == "refused");
    CHECK(answered["message"] == "Not run.");
    CHECK(answered["data"]["count"] == 2);
    CHECK(answered["data"]["item"] == json{ { "plugin", "Fallout4.esm" }, { "localId", 0x800 } });
}
