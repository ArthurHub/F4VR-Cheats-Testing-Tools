#include "ConsoleCommands.h"

namespace cheat_tools_vr::areas::developer::console
{
    namespace
    {
        std::string_view trim(std::string_view text)
        {
            const auto first = text.find_first_not_of(" \t\r");
            if (first == std::string_view::npos) {
                return {};
            }
            return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
        }
    }

    /**
     * The commands of a command, one a line, trimmed, the blank lines left out: a shortcut's commands run in order.
     */
    std::vector<std::string> commandLines(std::string_view command)
    {
        std::vector<std::string> lines;
        while (!command.empty()) {
            const auto end = command.find('\n');
            if (const auto line = trim(command.substr(0, end)); !line.empty()) {
                lines.emplace_back(line);
            }
            if (end == std::string_view::npos) {
                break;
            }
            command.remove_prefix(end + 1);
        }
        return lines;
    }

}
