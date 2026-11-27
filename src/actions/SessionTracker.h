#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "ActionRegistry.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheat_tools_vr::actions
{
    /**
     * What the mod changed in this session, which the front page lists and Reset puts back: the temporary actions the
     * mod turned on. Scoped to the mod's own runs, and emptied when the session ends (a save load or a new game).
     * Restorable values join it with the first restorable action.
     */
    class SessionTracker
    {
    public:
        /**
         * The result of turning one action off.
         */
        struct ResetEntry
        {
            std::string id;
            ActionResult result;
        };

        explicit SessionTracker(ActionRegistry& registry);
        // the registry's listener holds this tracker's address
        SessionTracker(const SessionTracker&) = delete;
        SessionTracker& operator=(const SessionTracker&) = delete;

        [[nodiscard]] std::vector<const Action*> onActions() const;
        ActionResult turnOff(std::string_view id);
        std::vector<ResetEntry> resetAll();
        void clear();

    private:
        void onRun(const Action& action, const ActionResult& result);

        ActionRegistry& _registry;
        // the ids the mod turned on, in that order
        std::vector<std::string> _turnedOn;
    };
}
