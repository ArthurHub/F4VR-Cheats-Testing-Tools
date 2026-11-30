#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <variant>
#include <vector>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::actions
{
    /**
     * A float or binary game setting's value, the two kinds the mod holds.
     */
    using SettingValue = std::variant<float, bool>;

    /**
     * How the store reads and writes a setting in the game, by its name ("fJumpHeightMin", "bForceGodMode:VR").
     */
    struct SettingAccess
    {
        // the setting's value now, empty where the game has no float or binary setting of that name
        std::function<std::optional<SettingValue>(const std::string&)> read;
        // sets the setting to a value of its kind
        std::function<void(const std::string&, const SettingValue&)> write;
    };

    /**
     * The game settings the mod changed in this session, each with its value from before the mod's first change. The
     * game does not save settings, so the session tracker puts every one back when a save loads.
     */
    class HeldSettings
    {
    public:
        /**
         * A held setting and the value it goes back to.
         */
        struct Held
        {
            std::string name;
            SettingValue original;
        };

        void setAccess(SettingAccess access);
        bool hold(const std::string& name, const SettingValue& value, std::function<void()> onPutBack = {});
        void putBack(std::string_view name);
        void putBackAll();

        [[nodiscard]] bool isHeld(const std::string_view name) const
        {
            return _held.contains(name);
        }

        [[nodiscard]] std::vector<Held> held() const;

    private:
        struct Entry
        {
            SettingValue original;
            std::function<void()> onPutBack;
        };

        SettingAccess _access;
        std::map<std::string, Entry, std::less<>> _held;
    };
}
