#include "SaveNames.h"

#include <format>

namespace cheats_tools::areas::developer
{
    /**
     * A save's name as the console's `save "<name>"` and a file name take it: without the characters a Windows file
     * name cannot hold (`"\/:*?<>|`) or control characters, and without the spaces at its ends. Empty when nothing is
     * left.
     */
    std::string cleanSaveName(const std::string_view name)
    {
        std::string clean;
        clean.reserve(name.size());
        for (const char c : name) {
            if (static_cast<unsigned char>(c) < 0x20 || std::string_view(R"("\/:*?<>|)").find(c) != std::string_view::npos) {
                continue;
            }
            clean.push_back(c);
        }
        const auto first = clean.find_first_not_of(' ');
        if (first == std::string::npos) {
            return {};
        }
        return clean.substr(first, clean.find_last_not_of(' ') - first + 1);
    }

    /**
     * A save's name after a prefix and a time of day, "Before Remove every item 14-32-05": dashes, as a file name cannot
     * hold a colon, so a second save a minute later does not overwrite the first.
     */
    std::string timedSaveName(const std::string_view prefix, const int hour, const int minute, const int second)
    {
        return std::format("{} {:02}-{:02}-{:02}", prefix, hour, minute, second);
    }
}
