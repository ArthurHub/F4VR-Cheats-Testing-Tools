#include <catch2/catch_test_macros.hpp>

#include "Resources.h"
#include "areas/developer/console/ConsoleShortcuts.h"
#include "common/CommonUtils.h"

using namespace cheat_tools_vr::areas::developer::console;

TEST_CASE("ConsoleShortcuts: each [[shortcut]] in the file's order, with its name and commands")
{
    const auto read = parseShortcuts(R"(
[[shortcut]]
name = "God mode"
commands = ["tgm"]

[[shortcut]]
name = "Test setup"
commands = ["tgm", "tcl", "player.additem f 1000"]

[[shortcut]]
name = "One text"
commands = "tai"
)");

    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    REQUIRE(read.shortcuts.size() == 3);
    CHECK(read.shortcuts[0].name == "God mode");
    CHECK(read.shortcuts[1].commands == std::vector<std::string>{ "tgm", "tcl", "player.additem f 1000" });
    CHECK(read.shortcuts[2].commands == std::vector<std::string>{ "tai" });
}

TEST_CASE("ConsoleShortcuts: one without a name or a command is left out and counted")
{
    const auto read = parseShortcuts(R"(
[[shortcut]]
commands = ["tgm"]

[[shortcut]]
name = "Nothing"
commands = []

[[shortcut]]
name = "Kept"
commands = ["tcl", ""]
)");

    CHECK(read.skipped == 2);
    REQUIRE(read.shortcuts.size() == 1);
    CHECK(read.shortcuts[0].commands == std::vector<std::string>{ "tcl" });
}

TEST_CASE("ConsoleShortcuts: a file that is not TOML says where, with no shortcuts")
{
    const auto read = parseShortcuts("[[shortcut]\nname = ");
    CHECK_FALSE(read.error.empty());
    CHECK(read.error.starts_with("line "));
    CHECK(read.shortcuts.empty());
    CHECK(parseShortcuts("").shortcuts.empty());
}

TEST_CASE("ConsoleShortcuts: the embedded defaults are read whole, God mode first")
{
    const auto defaults = f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_SHORTCUTS);
    REQUIRE(defaults);
    const auto read = parseShortcuts(*defaults);
    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    REQUIRE(read.shortcuts.size() >= 2);
    CHECK(read.shortcuts[0].commands == std::vector<std::string>{ "tgm" });
}
