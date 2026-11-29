#include <catch2/catch_test_macros.hpp>

#include "Resources.h"
#include "areas/items/ItemKits.h"
#include "common/CommonUtils.h"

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

TEST_CASE("ItemKits: a file that is not TOML gives its error and no kits")
{
    const auto read = parseKits("[[kit]\nname = ");

    CHECK_FALSE(read.error.empty());
    CHECK(read.kits.empty());
}

TEST_CASE("ItemKits: the shipped kits all read")
{
    const auto defaults = f4cf::common::getEmbeddedResourceAsStringIfExists(IDR_KITS);
    REQUIRE(defaults);

    const auto read = parseKits(*defaults);

    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    CHECK(read.kits.size() == 6);
}
