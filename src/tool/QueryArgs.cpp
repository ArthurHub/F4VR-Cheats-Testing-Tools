#include "QueryArgs.h"

#include <algorithm>
#include <format>
#include <stdexcept>

namespace cheats_tools::tool
{
    /**
     * A text argument of a devbench call by name, the fallback where it is not given. Another type throws, so a mistyped
     * call says so rather than answering for the fallback.
     */
    std::string textArg(const nlohmann::json& args, const std::string_view name, const std::string_view fallback)
    {
        const auto found = args.find(name);
        if (found == args.end()) {
            return std::string(fallback);
        }
        if (!found->is_string()) {
            throw std::invalid_argument(std::format("{} must be a text", name));
        }
        return found->get<std::string>();
    }

    /**
     * A switch argument by name, false where it is not given; another type throws.
     */
    bool flagArg(const nlohmann::json& args, const std::string_view name)
    {
        const auto found = args.find(name);
        if (found == args.end()) {
            return false;
        }
        if (!found->is_boolean()) {
            throw std::invalid_argument(std::format("{} must be true or false", name));
        }
        return found->get<bool>();
    }

    /**
     * How many entries a query lists: `limit` where given, DEFAULT_LIMIT where not, at most `max`. A limit that is not a
     * whole number of at least 1 throws.
     */
    std::size_t limitArg(const nlohmann::json& args, const std::size_t max)
    {
        const auto found = args.find("limit");
        if (found == args.end()) {
            return (std::min)(DEFAULT_LIMIT, max);
        }
        if (!found->is_number_integer() || found->get<std::int64_t>() < 1) {
            throw std::invalid_argument(std::format("limit must be a whole number from 1 to {}", max));
        }
        return (std::min)(found->get<std::size_t>(), max);
    }
}
