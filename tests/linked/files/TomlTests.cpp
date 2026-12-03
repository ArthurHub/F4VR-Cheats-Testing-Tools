#include <catch2/catch_test_macros.hpp>

#include <string>
#include <variant>

#include "files/Toml.h"

using cheats_tools::files::parseToml;

TEST_CASE("Toml: a file's text as a table, or where it is not TOML, the line and what is wrong")
{
    const auto table = parseToml("[[kit]]\nname = \"Starter\"\n");
    REQUIRE(std::holds_alternative<toml::table>(table));
    CHECK(std::get<toml::table>(table)["kit"][0]["name"].value_or(std::string()) == "Starter");

    const auto broken = parseToml("[[kit]]\nname = \"Unclosed\n");
    REQUIRE(std::holds_alternative<std::string>(broken));
    CHECK(std::get<std::string>(broken).starts_with("line 2: "));
}
