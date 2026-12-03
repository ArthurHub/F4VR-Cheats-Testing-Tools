#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <string>
#include <variant>

#include "favorites/FavoritesFile.h"

using namespace cheats_tools::favorites;
using cheats_tools::actions::FormRef;
using cheats_tools::actions::ParamValues;

namespace
{
    const FormRef STIMPAK{ .plugin = "Fallout4.esm", .localId = 0x023736 };
}

TEST_CASE("FavoritesFile: parameters read back from their inline table as they were written")
{
    const ParamValues params{ { "item", STIMPAK }, { "count", 25 }, { "blend", true }, { "x", -1234.5f }, { "command", std::string("player.additem f 100\nsay \"done\"") } };

    const auto read = parseParams(paramsText(params));

    REQUIRE(std::holds_alternative<ParamValues>(read));
    CHECK(sameParams(std::get<ParamValues>(read), params));
    CHECK(std::get<ParamValues>(parseParams("")).empty());
    CHECK(std::get<ParamValues>(parseParams("{}")).empty());
}

TEST_CASE("FavoritesFile: parameters that are no table, or hold no parameter's value, say what is wrong")
{
    CHECK(std::holds_alternative<std::string>(parseParams("{ count = ")));
    CHECK(std::get<std::string>(parseParams("{ list = [1, 2] }")) == "list is not true or false, a number, a text or a form");
    CHECK(std::holds_alternative<std::string>(parseParams("{ item = { plugin = \"Fallout4.esm\" } }")));
    CHECK(std::holds_alternative<std::string>(parseParams("{ count = 9999999999 }")));
}

TEST_CASE("FavoritesFile: each [[favorite]] in the file's order, one with no action or a parameter that is no value left out and counted")
{
    const auto read = parseFavorites(R"(
[[favorite]]
action = "items.add"
params = { item = { plugin = "Fallout4.esm", form = 0x023736 }, count = 25 }
name = "Stimpak"
kept = "2026-12-01T10:00:00"

[[favorite]]
action = "player.godMode"

[[favorite]]
name = "No action"

[[favorite]]
action = "items.add"
params = { item = [1] }
)");

    CHECK(read.error.empty());
    CHECK(read.skipped == 2);
    REQUIRE(read.favorites.size() == 2);
    CHECK(read.favorites[0].action == "items.add");
    CHECK(sameParams(read.favorites[0].params, { { "item", STIMPAK }, { "count", 25 } }));
    CHECK(read.favorites[0].name == "Stimpak");
    CHECK(read.favorites[0].kept == "2026-12-01T10:00:00");
    CHECK(read.favorites[1].action == "player.godMode");
    CHECK(read.favorites[1].params.empty());
    CHECK(read.favorites[1].name.empty());
}

TEST_CASE("FavoritesFile: a file that is not TOML says where, with no favorites")
{
    const auto read = parseFavorites("[[favorite]]\naction = \"items.add\nname = 1\n");

    CHECK(read.favorites.empty());
    CHECK(read.error.starts_with("line 2"));
}

TEST_CASE("FavoritesFile: a missing file is no favorites, and a write reads back whole, with no file left beside it")
{
    const auto folder = std::filesystem::temp_directory_path() / "CheatsToolsFO4VR-tests" / "favorites-file";
    std::filesystem::remove_all(folder);
    const auto file = folder / FAVORITES_FILE;

    const auto none = readFavorites(file);
    CHECK(none.favorites.empty());
    CHECK(none.error.empty());

    const std::vector<Favorite> favorites{ { .action = "items.add", .params = { { "item", STIMPAK }, { "count", 25 } }, .name = "Stimpak \"25\"", .kept = "2026-12-01T10:00:00" },
        { .action = "developer.console", .params = { { "command", std::string("tgm\ntcl") } }, .name = "God and clip", .kept = "2026-12-01T11:00:00" } };
    CHECK(writeFavorites(file, favorites).empty());

    const auto read = readFavorites(file);
    CHECK(read.error.empty());
    REQUIRE(read.favorites.size() == 2);
    CHECK(read.favorites[0].name == "Stimpak \"25\"");
    CHECK(sameParams(read.favorites[0].params, favorites[0].params));
    CHECK(std::get<std::string>(read.favorites[1].params.at("command")) == "tgm\ntcl");
    CHECK_FALSE(std::filesystem::exists(folder / "Favorites.toml.tmp"));

    std::error_code ignored;
    std::filesystem::remove_all(folder, ignored);
}
