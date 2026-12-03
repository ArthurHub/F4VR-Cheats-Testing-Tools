#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

#include "tool/QueryArgs.h"

using namespace cheats_tools::tool;
using json = nlohmann::json;

TEST_CASE("QueryArgs: a text, a switch and a limit, their defaults where not given")
{
    const json args{ { "query", "raider" }, { "keywords", true }, { "limit", 20 } };

    CHECK(textArg(args, "query", "") == "raider");
    CHECK(textArg(args, "source", "all") == "all");
    CHECK(flagArg(args, "keywords"));
    CHECK_FALSE(flagArg(args, "slots"));
    CHECK(limitArg(args, 500) == 20);
    CHECK(limitArg(json::object(), 500) == DEFAULT_LIMIT);
    // a limit over the most is the most
    CHECK(limitArg({ { "limit", 5000 } }, 500) == 500);
}

TEST_CASE("QueryArgs: an argument of another type, or a limit under 1, throws")
{
    CHECK_THROWS_AS(textArg({ { "query", 5 } }, "query", ""), std::invalid_argument);
    CHECK_THROWS_AS(flagArg({ { "keywords", "yes" } }, "keywords"), std::invalid_argument);
    CHECK_THROWS_AS(limitArg({ { "limit", 0 } }, 500), std::invalid_argument);
    CHECK_THROWS_AS(limitArg({ { "limit", "10" } }, 500), std::invalid_argument);
}
