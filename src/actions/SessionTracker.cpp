#include "SessionTracker.h"

#include <algorithm>
#include <exception>
#include <format>

namespace cheats_tools::actions
{
    /**
     * Follows every run of the registry, which must not run after the tracker is gone.
     */
    SessionTracker::SessionTracker(ActionRegistry& registry)
        : _registry(registry)
    {
        _registry.addRunListener([this](const Action& action, const Params& params, const ActionResult& result) {
            onRun(action, params, result);
        });
    }

    /**
     * The temporary actions the mod turned on that are still on, as the game has it now, in the order turned on. One
     * turned off by other means, as the console, is no longer listed.
     */
    std::vector<const Action*> SessionTracker::onActions() const
    {
        std::vector<const Action*> list;
        for (const auto& id : _turnedOn) {
            const auto action = _registry.find(id);
            if (action && action->isOn()) {
                list.push_back(action);
            }
        }
        return list;
    }

    /**
     * Turns off one action the mod turned on, as its row on the front page does. One that is not listed is refused;
     * one that is still on afterwards stays listed.
     */
    ActionResult SessionTracker::turnOff(const std::string_view id)
    {
        const auto action = _registry.find(id);
        if (!action || std::ranges::find(_turnedOn, id) == _turnedOn.end() || !action->isOn()) {
            return ActionResult::refused(std::format("Not turned off: {} is not on.", id));
        }
        ActionResult result;
        try {
            result = action->turnOff();
        } catch (const std::exception& e) {
            result = ActionResult::failed(std::format("Failed: {}", e.what()));
        }
        if (!action->isOn()) {
            std::erase(_turnedOn, action->id);
        }
        return result;
    }

    /**
     * Turns off every action that is on, and tells how each went. One that is still on afterwards stays listed; one
     * already off by other means is dropped without a run.
     */
    std::vector<SessionTracker::ResetEntry> SessionTracker::resetAll()
    {
        std::vector<ResetEntry> entries;
        for (const auto action : onActions()) {
            ActionResult result;
            try {
                result = action->turnOff();
            } catch (const std::exception& e) {
                result = ActionResult::failed(std::format("Failed: {}", e.what()));
            }
            entries.push_back({ .id = action->id, .result = std::move(result) });
        }
        std::erase_if(_turnedOn, [this](const std::string& id) {
            const auto action = _registry.find(id);
            return !action || !action->isOn();
        });
        return entries;
    }

    /**
     * Forgets what was tracked, as the session ends: a load starts with the mod's cheats off and no last action, and
     * every setting the mod held is put back, as the game does not save settings.
     */
    void SessionTracker::clear()
    {
        _turnedOn.clear();
        _settings.putBackAll();
        _spawns.clear();
        _lastAction.reset();
    }

    /**
     * Keeps a run as the last action where `canRerun` allows it, refused or failed too, so Rerun tries it again, its
     * targets left out as a favorite leaves them, so Rerun acts on their default. Records
     * a temporary action a run left on, keeping its place if it was on already, and drops one a run left off.
     */
    void SessionTracker::onRun(const Action& action, const Params& params, const ActionResult& result)
    {
        if (canRerun(action)) {
            _lastAction = LastAction{ .action = action.id,
                .params = withoutTargets(action, params.values()),
                .name = action.describe ? action.describe(params) : std::string(),
                .result = result,
                .serial = ++_lastSerial };
        }
        if (action.actionClass != ActionClass::Temporary || !result.isDone()) {
            return;
        }
        if (!action.isOn()) {
            std::erase(_turnedOn, action.id);
        } else if (std::ranges::find(_turnedOn, action.id) == _turnedOn.end()) {
            _turnedOn.push_back(action.id);
        }
    }
}
