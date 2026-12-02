#include <catch2/catch_test_macros.hpp>

#include <format>
#include <optional>

#include <stdexcept>

#include "tool/ActionJson.h"

using namespace cheats_tools;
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
        .actionClass = actions::ActionClass::Persistent,
        .params = { { .name = "count", .type = actions::ParamType::Int, .defaultValue = 1 }, { .name = "item", .type = actions::ParamType::Form } },
        .run = [](const actions::Params&) {
            return actions::ActionResult::done("Added.");
        } };
    const auto listed = tool::toJson(action);
    CHECK(listed["id"] == "test.add");
    CHECK(listed["class"] == "persistent");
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

TEST_CASE("ActionJson: a value action with the value its row shows, null while it has none")
{
    std::optional<actions::ValueSpec> spec = actions::ValueSpec{ .value = 6.0f, .min = 1.0f, .max = 11.0f, .detail = "Up to 11." };
    const actions::Action action{ .id = "test.value",
        .actionClass = actions::ActionClass::Persistent,
        .params = { { .name = "value", .type = actions::ParamType::Int } },
        .run =
            [](const actions::Params&) {
                return actions::ActionResult::done("Set.");
            },
        .readValue =
            [&spec] {
                return spec;
            } };

    CHECK(tool::toJson(action)["value"] == json{ { "value", 6.0f }, { "min", 1.0f }, { "max", 11.0f }, { "detail", "Up to 11." } });
    spec = actions::ValueSpec{ .value = 2.0f, .min = 1.0f, .max = 3.0f, .choices = { "A", "B", "C" }, .stops = { 1.0f, 3.0f }, .text = [](const float value) {
                                  return std::format("#{:.0f}", value);
                              } };
    const auto value = tool::toJson(action)["value"];
    CHECK(value["text"] == "#2");
    CHECK(value["choices"] == json{ "A", "B", "C" });
    CHECK(value["stops"] == json{ 1.0f, 3.0f });
    spec.reset();
    CHECK(tool::toJson(action)["value"].is_null());
}
