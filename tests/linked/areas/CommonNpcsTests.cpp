#include <catch2/catch_test_macros.hpp>

#include "Resources.h"
#include "areas/actors/CommonNpcs.h"
#include "common/CommonUtils.h"

using namespace cheats_tools::areas::actors;

TEST_CASE("CommonNpcs: each [[group]] in the file's order, with its name and NPCs")
{
    const auto read = parseCommonNpcs(R"(
[[group]]
name = "Raiders"
npcs = [
    { plugin = "Fallout4.esm", form = 0x0D0E2B },
    { plugin = "Fallout4.esm", form = 0x108B1E },
]

[[group]]
name = "Mod creatures"
npcs = [{ plugin = "MyMod.esl", form = 0x800 }]
)");

    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    REQUIRE(read.groups.size() == 2);
    CHECK(read.groups[0].name == "Raiders");
    REQUIRE(read.groups[0].npcs.size() == 2);
    CHECK(read.groups[0].npcs[0].plugin == "Fallout4.esm");
    CHECK(read.groups[0].npcs[0].localId == 0x0D0E2B);
    CHECK(read.groups[1].npcs[0].localId == 0x800);
}

TEST_CASE("CommonNpcs: an NPC missing what it needs is left out and counted, and so is a group left with none")
{
    const auto read = parseCommonNpcs(R"(
[[group]]
name = "Some good"
npcs = [
    { plugin = "Fallout4.esm", form = 0x0F },
    { form = 0x0F },
    { plugin = "Fallout4.esm" },
    { plugin = "", form = 0x0F },
    { plugin = "Fallout4.esm", form = 0x1000000 },
]

[[group]]
name = "None good"
npcs = [{ plugin = "Fallout4.esm" }]

[[group]]
npcs = [{ plugin = "Fallout4.esm", form = 0x0F }]
)");

    CHECK(read.error.empty());
    REQUIRE(read.groups.size() == 1);
    CHECK(read.groups[0].npcs.size() == 1);
    // four NPCs of the first group, the second group's NPC and the group, and the group with no name
    CHECK(read.skipped == 7);
}

TEST_CASE("CommonNpcs: a file that is not TOML says where, with no groups")
{
    const auto read = parseCommonNpcs("[[group]\nname = ");
    CHECK_FALSE(read.error.empty());
    CHECK(read.error.starts_with("line "));
    CHECK(read.groups.empty());
}

TEST_CASE("CommonNpcs: the embedded defaults are TOML, every group with a name and NPCs")
{
    const auto defaults = f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_COMMON_NPCS);
    REQUIRE(defaults.has_value());
    const auto read = parseCommonNpcs(*defaults);
    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    CHECK_FALSE(read.groups.empty());
}
