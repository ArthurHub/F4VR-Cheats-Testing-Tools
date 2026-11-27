#pragma once

#include <string_view>

#include <nlohmann/json.hpp>

#include "actions/Action.h"

// The actions as devbench's JSON has them: no game, so the linked tests check it as it is.

namespace cheat_tools_vr::tool
{
    std::string_view className(actions::ActionClass actionClass);
    std::string_view typeName(actions::ParamType type);
    std::string_view statusName(actions::ResultStatus status);

    nlohmann::json toJson(const actions::Value& value);
    nlohmann::json toJson(const actions::ActionResult& result);
    nlohmann::json toJson(const actions::Action& action);

    actions::Value valueFromJson(const nlohmann::json& json);
    actions::ParamValues paramsFromJson(const nlohmann::json& json);
}
