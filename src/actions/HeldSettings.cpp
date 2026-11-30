#include "HeldSettings.h"

#include <utility>

namespace cheats_tools::actions
{
    /**
     * The game side, given once at load. Until then every hold is refused.
     */
    void HeldSettings::setAccess(SettingAccess access)
    {
        _access = std::move(access);
    }

    /**
     * Sets a setting and keeps its value from before the first hold, which a later hold does not replace.
     * `onPutBack` runs after the setting goes back, as the game may keep something computed from it; a later hold
     * that gives one replaces it. False, with nothing changed, where the game has no setting of the value's kind.
     */
    bool HeldSettings::hold(const std::string& name, const SettingValue& value, std::function<void()> onPutBack)
    {
        if (!_access.read || !_access.write) {
            return false;
        }
        const auto current = _access.read(name);
        if (!current || current->index() != value.index()) {
            return false;
        }
        const auto entry = _held.try_emplace(name, Entry{ .original = *current }).first;
        if (onPutBack) {
            entry->second.onPutBack = std::move(onPutBack);
        }
        _access.write(name, value);
        return true;
    }

    /**
     * Puts a held setting back to its value from before the mod changed it, then runs its `onPutBack`. A setting that
     * is not held is left as it is.
     */
    void HeldSettings::putBack(const std::string_view name)
    {
        const auto found = _held.find(name);
        if (found == _held.end()) {
            return;
        }
        const std::string key = found->first;
        auto entry = std::move(found->second);
        _held.erase(found);
        _access.write(key, entry.original);
        if (entry.onPutBack) {
            entry.onPutBack();
        }
    }

    /**
     * Puts every held setting back, as a load does.
     */
    void HeldSettings::putBackAll()
    {
        while (!_held.empty()) {
            putBack(_held.begin()->first);
        }
    }

    std::vector<HeldSettings::Held> HeldSettings::held() const
    {
        std::vector<Held> list;
        for (const auto& [name, entry] : _held) {
            list.push_back({ .name = name, .original = entry.original });
        }
        return list;
    }
}
