#include "ActionRegistry.h"

#include <algorithm>
#include <exception>
#include <format>
#include <optional>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <variant>

namespace cheat_tools_vr::actions
{
    namespace
    {
        static_assert(std::is_same_v<std::variant_alternative_t<static_cast<std::size_t>(ParamType::Bool), Value>, bool>);
        static_assert(std::is_same_v<std::variant_alternative_t<static_cast<std::size_t>(ParamType::Int), Value>, int>);
        static_assert(std::is_same_v<std::variant_alternative_t<static_cast<std::size_t>(ParamType::Float), Value>, float>);
        static_assert(std::is_same_v<std::variant_alternative_t<static_cast<std::size_t>(ParamType::String), Value>, std::string>);
        static_assert(std::is_same_v<std::variant_alternative_t<static_cast<std::size_t>(ParamType::Form), Value>, FormRef>);

        bool isOfType(const Value& value, const ParamType type)
        {
            return value.index() == static_cast<std::size_t>(type);
        }

        const char* typeName(const ParamType type)
        {
            switch (type) {
            case ParamType::Bool:
                return "true or false";
            case ParamType::Int:
                return "a whole number";
            case ParamType::Float:
                return "a number";
            case ParamType::String:
                return "a text";
            case ParamType::Form:
                return "a form";
            }
            return "?";
        }

        /**
         * The given value as the parameter's type: as it is, or a whole number widened to a float, which devbench's JSON
         * cannot tell apart. Empty when it is of another type.
         */
        std::optional<Value> toParamType(const Value& given, const ParamType type)
        {
            if (isOfType(given, type)) {
                return given;
            }
            if (type == ParamType::Float && std::holds_alternative<int>(given)) {
                return Value(static_cast<float>(std::get<int>(given)));
            }
            return std::nullopt;
        }

        /**
         * Checks the given parameters against the action's and fills in the defaults: the handler's parameters, or the
         * refusal that names the first that is unknown, missing or of another type.
         */
        std::variant<Params, ActionResult> checkParams(const Action& action, const ParamValues& given)
        {
            for (const auto& name : given | std::views::keys) {
                if (std::ranges::none_of(action.params, [&](const ParamDef& def) {
                        return def.name == name;
                    })) {
                    return ActionResult::refused(std::format("Not run: {} has no parameter {}.", action.id, name));
                }
            }
            ParamValues values;
            for (const auto& def : action.params) {
                const auto it = given.find(def.name);
                if (it == given.end()) {
                    if (!def.defaultValue) {
                        return ActionResult::refused(std::format("Not run: {} needs {}.", action.id, def.name));
                    }
                    values.emplace(def.name, *def.defaultValue);
                    continue;
                }
                auto value = toParamType(it->second, def.type);
                if (!value) {
                    return ActionResult::refused(std::format("Not run: {} of {} must be {}.", def.name, action.id, typeName(def.type)));
                }
                values.emplace(def.name, std::move(*value));
            }
            return Params(std::move(values));
        }
    }

    /**
     * Registers an action, at load. A bad definition is a bug in the mod, so it throws: an empty or taken id, no
     * handler, a temporary action that cannot tell it is on or turn itself off, or a parameter's name taken or its
     * default of another type.
     */
    void ActionRegistry::add(Action action)
    {
        if (action.id.empty() || !action.run) {
            throw std::invalid_argument(std::format("action '{}': needs an id and a handler", action.id));
        }
        if (find(action.id)) {
            throw std::invalid_argument(std::format("action '{}': the id is taken", action.id));
        }
        if (action.actionClass == ActionClass::Temporary && (!action.isOn || !action.turnOff)) {
            throw std::invalid_argument(std::format("action '{}': a temporary action needs isOn and turnOff", action.id));
        }
        for (auto it = action.params.begin(); it != action.params.end(); ++it) {
            if (std::any_of(action.params.begin(), it, [&](const ParamDef& def) {
                    return def.name == it->name;
                })) {
                throw std::invalid_argument(std::format("action '{}': parameter '{}' is defined twice", action.id, it->name));
            }
            if (it->defaultValue && !isOfType(*it->defaultValue, it->type)) {
                throw std::invalid_argument(std::format("action '{}': the default of '{}' is not {}", action.id, it->name, typeName(it->type)));
            }
        }
        _actions.push_back(std::make_unique<Action>(std::move(action)));
    }

    /**
     * The action of the id, or null when there is none.
     */
    const Action* ActionRegistry::find(const std::string_view id) const
    {
        const auto it = std::ranges::find_if(_actions, [id](const auto& action) {
            return action->id == id;
        });
        return it != _actions.end() ? it->get() : nullptr;
    }

    /**
     * Every action, in the order registered.
     */
    std::vector<const Action*> ActionRegistry::actions() const
    {
        std::vector<const Action*> list;
        list.reserve(_actions.size());
        for (const auto& action : _actions) {
            list.push_back(action.get());
        }
        return list;
    }

    /**
     * Runs the action of the id with the given parameters, and tells the listeners. An unknown id or a bad parameter is
     * refused before the handler; a handler that throws has failed, with what it threw as the message.
     */
    ActionResult ActionRegistry::run(const std::string_view id, const ParamValues& given)
    {
        const auto action = find(id);
        if (!action) {
            return ActionResult::refused(std::format("Not run: there is no action {}.", id));
        }
        auto checked = checkParams(*action, given);
        if (const auto refusal = std::get_if<ActionResult>(&checked)) {
            return std::move(*refusal);
        }
        const auto& params = std::get<Params>(checked);

        ActionResult result;
        try {
            result = action->run(params);
        } catch (const std::exception& e) {
            result = ActionResult::failed(std::format("Failed: {}", e.what()));
        }
        for (const auto& listener : _listeners) {
            listener(*action, params, result);
        }
        return result;
    }

    /**
     * Adds a listener for every run that reaches a handler. It lives as long as the registry: whatever it holds must
     * not end before the registry's last run.
     */
    void ActionRegistry::addRunListener(RunListener listener)
    {
        _listeners.push_back(std::move(listener));
    }
}
