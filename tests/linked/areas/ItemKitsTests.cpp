#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <string>

#include "Resources.h"
#include "areas/items/ItemKits.h"
#include "core/common/CommonUtils.h"

using namespace cheats_tools::areas::items;

TEST_CASE("ItemKits: each [[kit]] in the file's order, with its name and items")
{
    const auto read = parseKits(R"(
[[kit]]
name = "Survival kit"
items = [
    { plugin = "Fallout4.esm", form = 0x023736, count = 25 },
    { plugin = "Fallout4.esm", form = 0x075FE4 },
]

[[kit]]
name = "Mod gear"
items = [{ plugin = "MyMod.esl", form = 0x800, count = 2 }]
)");

    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    REQUIRE(read.kits.size() == 2);
    CHECK(read.kits[0].name == "Survival kit");
    REQUIRE(read.kits[0].items.size() == 2);
    CHECK(read.kits[0].items[0].plugin == "Fallout4.esm");
    CHECK(read.kits[0].items[0].localId == 0x023736);
    CHECK(read.kits[0].items[0].count == 25);
    CHECK(read.kits[0].items[1].count == 1);
    CHECK(read.kits[1].items[0].localId == 0x800);
}

TEST_CASE("ItemKits: an item missing what it needs is left out and counted, and so is a kit left with none")
{
    const auto read = parseKits(R"(
[[kit]]
name = "Some good"
items = [
    { plugin = "Fallout4.esm", form = 0x0F, count = 100 },
    { form = 0x0F },
    { plugin = "Fallout4.esm" },
    { plugin = "Fallout4.esm", form = 0x0F, count = 0 },
    { plugin = "Fallout4.esm", form = 0x1000000 },
]

[[kit]]
name = "None good"
items = [{ plugin = "Fallout4.esm" }]

[[kit]]
items = [{ plugin = "Fallout4.esm", form = 0x0F }]
)");

    CHECK(read.error.empty());
    REQUIRE(read.kits.size() == 1);
    CHECK(read.kits[0].items.size() == 1);
    // four items of the first kit, the second kit's item and the kit, and the kit with no name
    CHECK(read.skipped == 7);
}

TEST_CASE("ItemKits: an item's mods in order, a bare form ID within the item's plugin, a table any plugin's")
{
    const auto read = parseKits(R"(
[[kit]]
name = "Scopes"
items = [
    { plugin = "Fallout4.esm", form = 0x04F46A, count = 2, mods = [0x1D4C2, { plugin = "MyMods.esl", form = 0x801 }] },
    { plugin = "Fallout4.esm", form = 0x04F46A, mods = [] },
]
)");

    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    REQUIRE(read.kits.size() == 1);
    REQUIRE(read.kits[0].items.size() == 2);
    const auto& mods = read.kits[0].items[0].mods;
    REQUIRE(mods.size() == 2);
    CHECK(mods[0].plugin == "Fallout4.esm");
    CHECK(mods[0].localId == 0x1D4C2);
    CHECK(mods[1].plugin == "MyMods.esl");
    CHECK(mods[1].localId == 0x801);
    CHECK(read.kits[0].items[0].count == 2);
    CHECK(read.kits[0].items[1].mods.empty());
}

TEST_CASE("ItemKits: an item with a mod it cannot read, or more copies with mods than the most, is left out")
{
    const auto read = parseKits(R"(
[[kit]]
name = "Bad mods"
items = [
    { plugin = "Fallout4.esm", form = 0x0F, mods = [0] },
    { plugin = "Fallout4.esm", form = 0x0F, mods = ["0x1D4C2"] },
    { plugin = "Fallout4.esm", form = 0x0F, mods = [{ form = 0x1D4C2 }] },
    { plugin = "Fallout4.esm", form = 0x0F, mods = 0x1D4C2 },
    { plugin = "Fallout4.esm", form = 0x0F, count = 101, mods = [0x1D4C2] },
    { plugin = "Fallout4.esm", form = 0x0F, count = 100, mods = [0x1D4C2] },
    { plugin = "Fallout4.esm", form = 0x0F, count = 101 },
]
)");

    CHECK(read.error.empty());
    REQUIRE(read.kits.size() == 1);
    CHECK(read.kits[0].items.size() == 2);
    CHECK(read.skipped == 5);
}

TEST_CASE("ItemKits: the shipped kits all read")
{
    const auto defaults = f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_KITS);
    REQUIRE(defaults);

    const auto read = parseKits(*defaults);

    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    CHECK(read.kits.size() == 16);
    // a scope kit's copies, each with the parts that make a rifle before its optic
    const auto laser = std::ranges::find(read.kits, std::string("Laser Rifle with scopes"), &ItemKit::name);
    REQUIRE(laser != read.kits.end());
    CHECK(laser->items.size() == 9);
    CHECK(laser->items[0].mods.size() == 3);
    CHECK(laser->section == "Scopes");
    CHECK(read.kits[0].section.empty());
}

TEST_CASE("ItemKits: a kit's section, none where it is left out, and a kit whose section is not text left out")
{
    const auto read = parseKits(R"(
[[kit]]
name = "Survival kit"
items = [{ plugin = "Fallout4.esm", form = 0x023736 }]

[[kit]]
name = "Hunting Rifle with scopes"
section = "Scopes"
items = [{ plugin = "Fallout4.esm", form = 0x04F46A }]

[[kit]]
name = "Bad section"
section = 3
items = [{ plugin = "Fallout4.esm", form = 0x04F46A }]
)");

    CHECK(read.skipped == 1);
    REQUIRE(read.kits.size() == 2);
    CHECK(read.kits[0].section.empty());
    CHECK(read.kits[1].section == "Scopes");
}
