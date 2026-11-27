#pragma once

#include <cstddef>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheat_tools_vr::areas::developer::console
{
    /**
     * The commands typed on the Console page, oldest first, a repeat moved to the newest, the oldest dropped past the
     * capacity; and the place Earlier and Later have reached in them. Kept in a file of one command a line, so it
     * outlives the session.
     */
    class CommandHistory
    {
    public:
        static constexpr std::size_t DEFAULT_CAPACITY = 100;

        explicit CommandHistory(const std::size_t capacity = DEFAULT_CAPACITY)
            : _capacity(capacity == 0 ? 1 : capacity)
        {}

        void add(const std::string& command);
        std::optional<std::string> earlier();
        std::optional<std::string> later();

        [[nodiscard]] bool hasEarlier() const
        {
            return _back < _commands.size();
        }

        [[nodiscard]] bool hasLater() const
        {
            return _back > 0;
        }

        [[nodiscard]] const std::vector<std::string>& commands() const
        {
            return _commands;
        }

        void load(const std::filesystem::path& path);
        bool save(const std::filesystem::path& path) const;

    private:
        std::vector<std::string> _commands;
        std::size_t _capacity;
        // how far back Earlier has gone: 0 is past the newest, at the text being typed
        std::size_t _back = 0;
    };
}
