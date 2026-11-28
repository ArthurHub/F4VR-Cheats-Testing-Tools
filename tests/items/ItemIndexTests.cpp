#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "items/ItemIndex.h"

using namespace cheat_tools_vr::items;
using cheat_tools_vr::search::SearchQuery;

namespace
{
    /**
     * Fallout4.esm, an empty DLC, a light mod at FE 001; the groups Energy (weapons) and Chems (aid).
     */
    std::vector<ItemPlugin> plugins()
    {
        return { { .name = "Fallout4.esm", .index = 0 }, { .name = "DLCEmpty.esm", .index = 1 }, { .name = "MyMod.esl", .light = true, .index = 1 } };
    }

    std::vector<ItemGroupDef> groups()
    {
        return { { .id = "energy", .type = ItemType::Weapon }, { .id = "chems", .type = ItemType::Aid } };
    }

    std::vector<ItemEntry> entries()
    {
        return {
            { .formId = 0x0000000F, .plugin = 0, .type = ItemType::Misc, .name = "Bottlecap" },
            { .formId = 0x0004F46A, .plugin = 0, .type = ItemType::Weapon, .groups = 0b01, .name = "Laser Gun" },
            { .formId = 0x0001F278, .plugin = 0, .type = ItemType::Ammo, .name = "10mm Round" },
            { .formId = 0x00023736, .plugin = 0, .type = ItemType::Aid, .groups = 0b10, .name = "Stimpak" },
            { .formId = 0xFE001801, .plugin = 2, .type = ItemType::Weapon, .groups = 0b01, .name = "\xC3\x89nergie Rifle" },
            { .formId = 0xFE001802, .plugin = 2, .type = ItemType::Ammo, .name = "Fusion Cell" },
        };
    }

    /**
     * The names of the items at the places given, in their order.
     */
    std::vector<std::string> names(const ItemIndex& index, const std::vector<std::size_t>& places)
    {
        std::vector<std::string> found;
        for (const auto place : places) {
            found.push_back(index.entries()[place].name);
        }
        return found;
    }

    /**
     * The place of the filter of a type, or of a group of it.
     */
    std::size_t filterOf(const ItemIndex& index, const ItemType type, const std::optional<std::size_t> group = std::nullopt)
    {
        std::size_t place = 0;
        while (place < index.filters().size() && !(index.filters()[place].type == type && index.filters()[place].group == group)) {
            ++place;
        }
        REQUIRE(place < index.filters().size());
        return place;
    }
}

TEST_CASE("Items: the sources are All plugins, All ammo, then each plugin with items in load order")
{
    const ItemIndex index(plugins(), groups(), entries());

    REQUIRE(index.sources().size() == 4);
    CHECK(index.sources()[0].kind == ItemSource::Kind::AllPlugins);
    CHECK(index.sources()[1].kind == ItemSource::Kind::AllAmmo);
    CHECK(index.sources()[2].kind == ItemSource::Kind::Plugin);
    CHECK(index.sources()[2].plugin == 0);
    CHECK(index.sources()[3].plugin == 2);
}

TEST_CASE("Items: the Type list is All, then each type followed by its groups")
{
    const ItemIndex index(plugins(), groups(), entries());
    const auto& filters = index.filters();

    REQUIRE(filters.size() == 1 + ITEM_TYPES.size() + 2);
    CHECK(!filters[0].type);
    CHECK(filters[1].type == ItemType::Weapon);
    CHECK(!filters[1].group);
    CHECK(filters[2].type == ItemType::Weapon);
    CHECK(filters[2].group == 0u);
    CHECK(filters[3].type == ItemType::Armor);
    CHECK(filters[6].type == ItemType::Aid);
    CHECK(filters[6].group == 1u);
}

TEST_CASE("Items: items are in name order, with no regard to case or accent")
{
    const ItemIndex index(plugins(), groups(), entries());

    CHECK(names(index, index.find(0, 0, SearchQuery())) == std::vector<std::string>{ "10mm Round", "Bottlecap", "\xC3\x89nergie Rifle", "Fusion Cell", "Laser Gun", "Stimpak" });
    CHECK(names(index, index.find(2, 0, SearchQuery())) == std::vector<std::string>{ "10mm Round", "Bottlecap", "Laser Gun", "Stimpak" });
}

TEST_CASE("Items: a source and a filter keep their items, and count them")
{
    const ItemIndex index(plugins(), groups(), entries());
    const auto energy = filterOf(index, ItemType::Weapon, 0);

    CHECK(names(index, index.find(0, energy, SearchQuery())) == std::vector<std::string>{ "\xC3\x89nergie Rifle", "Laser Gun" });
    CHECK(names(index, index.find(3, filterOf(index, ItemType::Weapon), SearchQuery())) == std::vector<std::string>{ "\xC3\x89nergie Rifle" });
    CHECK(index.count(0, 0) == 6);
    CHECK(index.count(0, energy) == 2);
    CHECK(index.count(2, energy) == 1);
    CHECK(index.count(3, filterOf(index, ItemType::Aid, 1)) == 0);
    CHECK(index.count(1, 0) == 2);
    CHECK(index.count(99, 0) == 0);
    CHECK(index.find(0, 99, SearchQuery()).empty());
}

TEST_CASE("Items: a query keeps the items each of its words starts a word of")
{
    const ItemIndex index(plugins(), groups(), entries());

    CHECK(names(index, index.find(0, 0, SearchQuery("ri"))) == std::vector<std::string>{ "\xC3\x89nergie Rifle" });
    CHECK(names(index, index.find(0, 0, SearchQuery("energie"))) == std::vector<std::string>{ "\xC3\x89nergie Rifle" });
    CHECK(names(index, index.find(0, 0, SearchQuery("gun las"))) == std::vector<std::string>{ "Laser Gun" });
    CHECK(index.find(0, 0, SearchQuery("aser")).empty());
    CHECK(index.find(3, 0, SearchQuery("stim")).empty());
}

TEST_CASE("Items: All ammo is every ammo, or only Flying BRICKS' rounds while there are any")
{
    const ItemIndex plain(plugins(), groups(), entries());
    CHECK(names(plain, plain.find(1, 0, SearchQuery())) == std::vector<std::string>{ "10mm Round", "Fusion Cell" });

    auto withBricks = entries();
    withBricks[5].flyingBricks = true;
    const ItemIndex bricks(plugins(), groups(), withBricks);
    CHECK(names(bricks, bricks.find(1, 0, SearchQuery())) == std::vector<std::string>{ "Fusion Cell" });
    CHECK(bricks.count(1, 0) == 1);
    CHECK(bricks.count(2, filterOf(bricks, ItemType::Ammo)) == 1);
}

TEST_CASE("Items: an item is found by its plugin, in any case, and its form ID within it")
{
    const ItemIndex index(plugins(), groups(), entries());

    const auto rifle = index.findForm("mymod.ESL", 0x801);
    REQUIRE(rifle);
    CHECK(index.entries()[*rifle].name == "\xC3\x89nergie Rifle");
    CHECK(index.localId(index.entries()[*rifle]) == 0x801);
    const auto laser = index.findForm("Fallout4.esm", 0x04F46A);
    REQUIRE(laser);
    CHECK(index.localId(index.entries()[*laser]) == 0x04F46A);
    CHECK(!index.findForm("Fallout4.esm", 0x801));
    CHECK(!index.findForm("Other.esp", 0x0F));
}

TEST_CASE("Items: what the scan gives out of range is left out")
{
    auto given = entries();
    given.push_back({ .formId = 0x05000001, .plugin = 7, .type = ItemType::Misc, .name = "Orphan" });
    given[0].groups = 0b100;
    // a weapon's group on an aid item counts in neither
    given[3].groups = 0b11;
    const ItemIndex index(plugins(), groups(), given);

    CHECK(index.entries().size() == 6);
    CHECK(!index.findForm("Fallout4.esm", 0x05000001));
    CHECK(index.count(0, filterOf(index, ItemType::Weapon, 0)) == 2);
    CHECK(index.count(0, filterOf(index, ItemType::Aid, 1)) == 1);
}

TEST_CASE("Items: an index of a game not read yet has nothing")
{
    const ItemIndex index;

    CHECK(index.sources().empty());
    CHECK(index.count(0, 0) == 0);
    CHECK(index.find(0, 0, SearchQuery()).empty());
}

TEST_CASE("Items: a source and a filter are found by their ids")
{
    const ItemIndex index(plugins(), groups(), entries());

    CHECK(index.sourceById("all") == 0u);
    CHECK(index.sourceById("ammo") == 1u);
    CHECK(index.sourceById("myMOD.esl") == 3u);
    CHECK(!index.sourceById("DLCEmpty.esm"));
    CHECK(index.filterById("all") == 0u);
    CHECK(index.filterById("weapons") == filterOf(index, ItemType::Weapon));
    CHECK(index.filterById("energy") == filterOf(index, ItemType::Weapon, 0));
    CHECK(index.filterId(filterOf(index, ItemType::Aid, 1)) == "chems");
    CHECK(index.filterId(filterOf(index, ItemType::Key)) == "keys");
    CHECK(!index.filterById("nothing"));
}
