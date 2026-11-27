#include <catch2/catch_test_macros.hpp>

#include "areas/developer/console/ConsoleCommands.h"

using namespace cheat_tools_vr::areas::developer::console;

TEST_CASE("ConsoleCommands: a command is its lines, trimmed, the blank ones left out")
{
    CHECK(commandLines("tgm") == std::vector<std::string>{ "tgm" });
    CHECK(commandLines("  tgm \r\n\n\ttcl\n") == std::vector<std::string>{ "tgm", "tcl" });
    CHECK(commandLines(" \n \t ").empty());
    CHECK(commandLines("").empty());
}
