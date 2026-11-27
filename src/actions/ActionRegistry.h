#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "Action.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheat_tools_vr::actions
{
    /**
     * Every action of the mod, by id, in the order registered, and the one way to run them.
     * Game thread only: the handlers reach the game, so a run from another thread is queued to it first.
     */
    class ActionRegistry
    {
    public:
        /**
         * Told of every run that reached its handler, with the parameters it got and its result.
         */
        using RunListener = std::function<void(const Action&, const Params&, const ActionResult&)>;

        void add(Action action);
        [[nodiscard]] const Action* find(std::string_view id) const;
        [[nodiscard]] std::vector<const Action*> actions() const;
        ActionResult run(std::string_view id, const ParamValues& given = {});
        void addRunListener(RunListener listener);

    private:
        // owned one by one, so a pointer to an action stays valid as more are added
        std::vector<std::unique_ptr<Action>> _actions;
        std::vector<RunListener> _listeners;
    };
}
