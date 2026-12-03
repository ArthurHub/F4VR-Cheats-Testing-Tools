#include "ActionJson.h"

#include <format>
#include <limits>
#include <stdexcept>

namespace cheats_tools::tool
{
    using namespace actions;

    /**
     * The class's name in devbench's answers.
     */
    std::string_view className(const ActionClass actionClass)
    {
        switch (actionClass) {
        case ActionClass::ReadOnly:
            return "readOnly";
        case ActionClass::Temporary:
            return "temporary";
        case ActionClass::Persistent:
            return "persistent";
        case ActionClass::Destructive:
            return "destructive";
        }
        return "?";
    }

    /**
     * The parameter type's name in devbench's answers.
     */
    std::string_view typeName(const ParamType type)
    {
        switch (type) {
        case ParamType::Bool:
            return "bool";
        case ParamType::Int:
            return "int";
        case ParamType::Float:
            return "float";
        case ParamType::String:
            return "string";
        case ParamType::Form:
            return "form";
        }
        return "?";
    }

    /**
     * The result status's name in devbench's answers.
     */
    std::string_view statusName(const ResultStatus status)
    {
        switch (status) {
        case ResultStatus::Done:
            return "done";
        case ResultStatus::Failed:
            return "failed";
        case ResultStatus::Refused:
            return "refused";
        case ResultStatus::Pending:
            return "pending";
        }
        return "?";
    }

    /**
     * A value as JSON: a form as `{ "plugin", "localId" }`, the rest as they are.
     */
    nlohmann::json toJson(const Value& value)
    {
        return std::visit(
            []<typename T>(const T& v) -> nlohmann::json {
                if constexpr (std::is_same_v<T, FormRef>) {
                    return { { "plugin", v.plugin }, { "localId", v.localId } };
                } else {
                    return v;
                }
            },
            value);
    }

    /**
     * A result as devbench answers it: `status`, `message`, and `data` as an object of its named values.
     */
    nlohmann::json toJson(const ActionResult& result)
    {
        auto data = nlohmann::json::object();
        for (const auto& [name, value] : result.data) {
            data[name] = toJson(value);
        }
        return { { "status", statusName(result.status) }, { "message", result.message }, { "data", std::move(data) } };
    }

    /**
     * An action as devbench lists it: `id`, `class`, and `params`, each with its `name`, `type` and `default` where it
     * has one, which makes it optional; a value action has `value` too, the game's now with its row's range and the
     * help line's detail, its `text` as the row writes it, its `choices` or `stops` where it has them, and `enabled`
     * false where its row cannot change it; null while there is none.
     */
    nlohmann::json toJson(const Action& action)
    {
        auto params = nlohmann::json::array();
        for (const auto& def : action.params) {
            nlohmann::json param{ { "name", def.name }, { "type", typeName(def.type) } };
            if (def.defaultValue) {
                param["default"] = toJson(*def.defaultValue);
            }
            params.push_back(std::move(param));
        }
        nlohmann::json entry{ { "id", action.id }, { "class", className(action.actionClass) }, { "params", std::move(params) } };
        if (action.readValue) {
            const auto spec = action.readValue();
            nlohmann::json value;
            if (spec) {
                value = { { "value", spec->value }, { "min", spec->min }, { "max", spec->max }, { "detail", spec->detail } };
                if (spec->text) {
                    value["text"] = spec->text(spec->value);
                }
                if (!spec->choices.empty()) {
                    value["choices"] = spec->choices;
                }
                if (!spec->stops.empty()) {
                    value["stops"] = spec->stops;
                }
                if (!spec->enabled) {
                    value["enabled"] = false;
                }
            }
            entry["value"] = std::move(value);
        }
        return entry;
    }

    /**
     * A value from JSON by its JSON type: true or false, a whole number as an int, any other number as a float, a text,
     * or a form as `{ "plugin", "localId" }` with the local form ID a number or a hex text ("0x800"). The registry
     * checks it against the parameter's type, and widens an int to a float. Anything else throws.
     */
    Value valueFromJson(const nlohmann::json& json)
    {
        if (json.is_boolean()) {
            return json.get<bool>();
        }
        if (json.is_number_integer()) {
            const auto number = json.get<std::int64_t>();
            if (number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()) {
                throw std::invalid_argument(std::format("{} is out of range", number));
            }
            return static_cast<int>(number);
        }
        if (json.is_number()) {
            return json.get<float>();
        }
        if (json.is_string()) {
            return json.get<std::string>();
        }
        if (json.is_object() && json.contains("plugin") && json.contains("localId") && json["plugin"].is_string()) {
            const auto& localId = json["localId"];
            if (localId.is_number_integer() && localId.get<std::int64_t>() >= 0 && localId.get<std::int64_t>() <= std::numeric_limits<std::uint32_t>::max()) {
                return FormRef{ .plugin = json["plugin"].get<std::string>(), .localId = static_cast<std::uint32_t>(localId.get<std::int64_t>()) };
            }
            if (localId.is_string()) {
                try {
                    const auto text = localId.get<std::string>();
                    return FormRef{ .plugin = json["plugin"].get<std::string>(), .localId = static_cast<std::uint32_t>(std::stoul(text, nullptr, 16)) };
                } catch (const std::logic_error&) {
                    // a text that is no hex number falls through to the error below
                }
            }
        }
        throw std::invalid_argument(std::format("{} is not a value: give true or false, a number, a text, or a form as {{\"plugin\", \"localId\"}}", json.dump()));
    }

    /**
     * The parameters of a run from a JSON object of name and value; null or missing is none. Throws on anything else.
     */
    ParamValues paramsFromJson(const nlohmann::json& json)
    {
        ParamValues values;
        if (json.is_null()) {
            return values;
        }
        if (!json.is_object()) {
            throw std::invalid_argument("params must be an object of name and value");
        }
        for (const auto& [name, value] : json.items()) {
            try {
                values.emplace(name, valueFromJson(value));
            } catch (const std::invalid_argument& e) {
                throw std::invalid_argument(std::format("{}: {}", name, e.what()));
            }
        }
        return values;
    }
}
