#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "items/ModIndex.h"

using namespace cheats_tools::items;
using cheats_tools::search::SearchQuery;

namespace
{
    // the attach points
    constexpr std::uint32_t RECEIVER = 0x100;
    constexpr std::uint32_t BARREL = 0x101;
    constexpr std::uint32_t MUZZLE = 0x102;
    constexpr std::uint32_t LEGENDARY = 0x103;
    constexpr std::uint32_t LINING = 0x104;
    // the target keywords
    constexpr std::uint32_t MA_COMBAT_RIFLE = 0x200;
    constexpr std::uint32_t MA_PIPE_GUN = 0x201;
    constexpr std::uint32_t MA_LEATHER = 0x202;
    // the mods
    constexpr std::uint32_t STANDARD_RECEIVER = 0x1001;
    constexpr std::uint32_t AUTOMATIC_RECEIVER = 0x1002;
    constexpr std::uint32_t PIPE_RECEIVER = 0x1003;
    constexpr std::uint32_t SHORT_BARREL = 0x1004;
    constexpr std::uint32_t LONG_BARREL = 0x1005;
    constexpr std::uint32_t SUPPRESSOR = 0x1006;
    constexpr std::uint32_t INSTIGATING = 0x1007;
    constexpr std::uint32_t CAVALIERS = 0x1008;
    constexpr std::uint32_t UNNAMED_BARREL = 0x1009;
    constexpr std::uint32_t SHADOWED_LINING = 0x100A;
    constexpr std::uint32_t MY_LONG_BARREL = 0xFE001001;

    /**
     * Fallout4.esm, a light mod at FE 001, and a plugin with no mods.
     */
    std::vector<ItemPlugin> plugins()
    {
        return { { .name = "Fallout4.esm", .index = 0 }, { .name = "MyMods.esl", .light = true, .index = 1 }, { .name = "Empty.esp", .index = 1 } };
    }

    /**
     * The attach points, Receiver and Muzzle named by the game, the others not, and the target keywords.
     */
    std::vector<ModKeyword> keywords()
    {
        return {
            { .formId = RECEIVER, .editorId = "ap_gun_Receiver", .name = "Receiver" },
            { .formId = BARREL, .editorId = "ap_gun_Barrel" },
            { .formId = MUZZLE, .editorId = "ap_gun_Muzzle", .name = "Muzzle" },
            { .formId = LEGENDARY, .editorId = "ap_Legendary" },
            { .formId = LINING, .editorId = "ap_armor_Lining" },
            { .formId = MA_COMBAT_RIFLE, .editorId = "ma_CombatRifle" },
            { .formId = MA_PIPE_GUN, .editorId = "ma_PipeGun" },
            { .formId = MA_LEATHER, .editorId = "ma_Armor_Leather" },
        };
    }

    /**
     * A combat rifle's receivers and barrels, the long one opening the muzzle, a pipe gun's receiver, the legendary
     * effects of a weapon and of an armor, a leather lining, an unnamed barrel that opens the muzzle, a light mod's own
     * Long Barrel, and two mods the index leaves out: one not of a weapon or an armor, one of a plugin not in the list.
     */
    std::vector<ModEntry> entries()
    {
        const std::vector rifle{ MA_COMBAT_RIFLE };
        return {
            { .formId = STANDARD_RECEIVER, .name = "Standard Receiver", .attachPoint = RECEIVER, .targetKeywords = rifle },
            { .formId = LONG_BARREL, .name = "Long Barrel", .attachPoint = BARREL, .attachParents = { MUZZLE }, .targetKeywords = rifle, .looseItem = 0x5005 },
            { .formId = AUTOMATIC_RECEIVER, .name = "Automatic Receiver", .attachPoint = RECEIVER, .targetKeywords = rifle },
            { .formId = PIPE_RECEIVER, .name = "Pipe Receiver", .attachPoint = RECEIVER, .targetKeywords = { MA_PIPE_GUN } },
            { .formId = SHORT_BARREL, .name = "Short Barrel", .attachPoint = BARREL, .targetKeywords = rifle },
            { .formId = SUPPRESSOR, .name = "Suppressor", .attachPoint = MUZZLE, .targetKeywords = rifle },
            { .formId = INSTIGATING, .name = "Instigating", .attachPoint = LEGENDARY },
            { .formId = CAVALIERS, .kind = ItemType::Armor, .name = "Cavalier's", .attachPoint = LEGENDARY },
            { .formId = UNNAMED_BARREL, .attachPoint = BARREL, .attachParents = { MUZZLE }, .targetKeywords = rifle },
            { .formId = SHADOWED_LINING, .kind = ItemType::Armor, .name = "Shadowed Lining", .attachPoint = LINING, .targetKeywords = { MA_LEATHER } },
            { .formId = MY_LONG_BARREL, .plugin = 1, .name = "Long Barrel", .attachPoint = BARREL, .targetKeywords = rifle },
            { .formId = 0x100B, .kind = ItemType::Misc, .name = "Robot Arm", .attachPoint = BARREL },
            { .formId = 0x0500100C, .plugin = 5, .name = "Lost Barrel", .attachPoint = BARREL, .targetKeywords = rifle },
        };
    }

    ModIndex index()
    {
        return { plugins(), keywords(), entries() };
    }

    /**
     * A combat rifle with nothing attached: its record's slots with Legendary last, as a record may list it.
     */
    ModTarget combatRifle()
    {
        return { .kind = ItemType::Weapon, .slots = { RECEIVER, BARREL, LEGENDARY }, .keywords = { MA_COMBAT_RIFLE } };
    }

    /**
     * A leather armor piece with nothing attached.
     */
    ModTarget leatherArm()
    {
        return { .kind = ItemType::Armor, .slots = { LINING, LEGENDARY }, .keywords = { MA_LEATHER } };
    }

    /**
     * The names of the mods at the places given, in their order.
     */
    std::vector<std::string> names(const ModIndex& mods, const std::vector<std::size_t>& places)
    {
        std::vector<std::string> found;
        for (const auto place : places) {
            found.push_back(mods.entries()[place].name);
        }
        return found;
    }

    /**
     * The attach points of a fit's slots, in their order.
     */
    std::vector<std::uint32_t> slotsOf(const ModFit& fit)
    {
        std::vector<std::uint32_t> slots;
        for (const auto& slot : fit.slots) {
            slots.push_back(slot.attachPoint);
        }
        return slots;
    }

    std::size_t placeOf(const ModIndex& mods, const std::uint32_t formId)
    {
        const auto place = mods.findFormId(formId);
        REQUIRE(place);
        return *place;
    }
}

TEST_CASE("Mods: a mod not of a weapon or an armor, or of a plugin not in the list, is left out")
{
    const auto mods = index();

    CHECK(mods.entries().size() == entries().size() - 2);
    CHECK(!mods.findFormId(0x100B));
    CHECK(!mods.findFormId(0x0500100C));
}

TEST_CASE("Mods: a legendary effect is a mod whose attach point is ap_Legendary")
{
    const auto mods = index();

    CHECK(mods.entries()[placeOf(mods, INSTIGATING)].legendary);
    CHECK(mods.entries()[placeOf(mods, CAVALIERS)].legendary);
    CHECK(!mods.entries()[placeOf(mods, LONG_BARREL)].legendary);
}

TEST_CASE("Mods: what fits is Legendary first, then the item's slots in its order, each slot's mods by name")
{
    const auto mods = index();
    const auto fit = mods.fit(combatRifle());

    REQUIRE(slotsOf(fit) == std::vector{ LEGENDARY, RECEIVER, BARREL });
    CHECK(fit.slots[0].legendary);
    CHECK(!fit.slots[1].legendary);
    CHECK(names(mods, fit.slots[0].mods) == std::vector<std::string>{ "Instigating" });
    CHECK(names(mods, fit.slots[1].mods) == std::vector<std::string>{ "Automatic Receiver", "Standard Receiver" });
    CHECK(names(mods, fit.slots[2].mods) == std::vector<std::string>{ "Long Barrel", "Long Barrel", "Short Barrel" });
    CHECK(fit.count() == 6);
}

TEST_CASE("Mods: two plugins' mods of one name are both listed, in load order")
{
    const auto mods = index();
    const auto fit = mods.fit(combatRifle());
    const auto& barrels = fit.slots[2].mods;

    REQUIRE(barrels.size() == 3);
    CHECK(mods.entries()[barrels[0]].formId == LONG_BARREL);
    CHECK(mods.entries()[barrels[1]].formId == MY_LONG_BARREL);
}

TEST_CASE("Mods: a mod fits where the item has every one of its target keywords")
{
    auto entries = ::entries();
    entries.push_back({ .formId = 0x100C, .name = "Pipe Rifle Receiver", .attachPoint = RECEIVER, .targetKeywords = { MA_COMBAT_RIFLE, MA_PIPE_GUN } });
    const ModIndex mods(plugins(), keywords(), entries);
    auto both = combatRifle();
    both.keywords = { MA_PIPE_GUN, MA_COMBAT_RIFLE };

    CHECK(mods.fits(placeOf(mods, AUTOMATIC_RECEIVER), combatRifle()));
    CHECK(!mods.fits(placeOf(mods, PIPE_RECEIVER), combatRifle()));
    CHECK(!mods.fits(placeOf(mods, 0x100C), combatRifle()));
    CHECK(mods.fits(placeOf(mods, 0x100C), both));
}

TEST_CASE("Mods: a mod with no target keywords fits any item of its kind that has its slot")
{
    const auto mods = index();
    auto noLegendary = combatRifle();
    noLegendary.slots = { RECEIVER, BARREL };

    CHECK(mods.fits(placeOf(mods, INSTIGATING), combatRifle()));
    CHECK(!mods.fits(placeOf(mods, INSTIGATING), noLegendary));
}

TEST_CASE("Mods: a weapon's mod does not fit an armor")
{
    const auto mods = index();
    const auto fit = mods.fit(leatherArm());

    REQUIRE(slotsOf(fit) == std::vector{ LEGENDARY, LINING });
    CHECK(names(mods, fit.slots[0].mods) == std::vector<std::string>{ "Cavalier's" });
    CHECK(names(mods, fit.slots[1].mods) == std::vector<std::string>{ "Shadowed Lining" });
    CHECK(!mods.fits(placeOf(mods, INSTIGATING), leatherArm()));
}

TEST_CASE("Mods: an item with no legendary slot has no Legendary")
{
    const auto mods = index();
    auto item = combatRifle();
    item.slots = { RECEIVER, BARREL };

    CHECK(slotsOf(mods.fit(item)) == std::vector{ RECEIVER, BARREL });
}

TEST_CASE("Mods: a slot an attached mod opens follows the item's own, with the mod attached")
{
    const auto mods = index();
    auto item = combatRifle();
    item.attached = { LONG_BARREL };
    const auto fit = mods.fit(item);

    REQUIRE(slotsOf(fit) == std::vector{ LEGENDARY, RECEIVER, BARREL, MUZZLE });
    CHECK(fit.slots[2].attached == placeOf(mods, LONG_BARREL));
    CHECK(!fit.slots[1].attached);
    CHECK(names(mods, fit.slots[3].mods) == std::vector<std::string>{ "Suppressor" });
}

TEST_CASE("Mods: an unnamed mod attached opens its slots and is not listed")
{
    const auto mods = index();
    auto item = combatRifle();
    item.attached = { UNNAMED_BARREL };
    const auto fit = mods.fit(item);

    REQUIRE(slotsOf(fit) == std::vector{ LEGENDARY, RECEIVER, BARREL, MUZZLE });
    CHECK(fit.slots[2].attached == placeOf(mods, UNNAMED_BARREL));
    CHECK(names(mods, fit.slots[2].mods) == std::vector<std::string>{ "Long Barrel", "Long Barrel", "Short Barrel" });
}

TEST_CASE("Mods: an attached mod that does not fit is listed in its slot")
{
    const auto mods = index();
    auto item = combatRifle();
    item.attached = { PIPE_RECEIVER, 0xDEAD };
    const auto fit = mods.fit(item);

    CHECK(fit.slots[1].attached == placeOf(mods, PIPE_RECEIVER));
    CHECK(names(mods, fit.slots[1].mods) == std::vector<std::string>{ "Automatic Receiver", "Pipe Receiver", "Standard Receiver" });
}

TEST_CASE("Mods: attaching replaces the slot's mod, and a slot that no longer opens loses its own")
{
    const auto mods = index();
    const auto longBarrel = mods.withAttached(combatRifle(), placeOf(mods, LONG_BARREL));
    const auto suppressed = mods.withAttached(longBarrel, placeOf(mods, SUPPRESSOR));
    const auto shortBarrel = mods.withAttached(suppressed, placeOf(mods, SHORT_BARREL));

    CHECK(longBarrel.attached == std::vector{ LONG_BARREL });
    CHECK(suppressed.attached == std::vector{ LONG_BARREL, SUPPRESSOR });
    CHECK(shortBarrel.attached == std::vector{ SHORT_BARREL });
    CHECK(mods.openSlots(shortBarrel) == std::vector{ RECEIVER, BARREL, LEGENDARY });
    CHECK(mods.withAttached(combatRifle(), mods.entries().size()).attached.empty());
}

TEST_CASE("Mods: a kit attaches its mods in order, a part before the slot it opens, and skips what does not fit")
{
    const auto mods = index();
    auto item = combatRifle();
    item.attached = { STANDARD_RECEIVER };

    // a muzzle before the barrel that opens it does not fit; after it, it does
    CHECK(mods.kitMod(item, placeOf(mods, SUPPRESSOR)) == KitMod::Skip);
    CHECK(mods.kitMod(item, placeOf(mods, LONG_BARREL)) == KitMod::Attach);
    const auto barrel = mods.withAttached(item, placeOf(mods, LONG_BARREL));
    CHECK(mods.kitMod(barrel, placeOf(mods, SUPPRESSOR)) == KitMod::Attach);
    // the default build's own mod is on already, another gun's mod and an armor's do not fit, a missing one is skipped
    CHECK(mods.kitMod(barrel, placeOf(mods, STANDARD_RECEIVER)) == KitMod::Attached);
    CHECK(mods.kitMod(barrel, placeOf(mods, PIPE_RECEIVER)) == KitMod::Skip);
    CHECK(mods.kitMod(barrel, placeOf(mods, SHADOWED_LINING)) == KitMod::Skip);
    CHECK(mods.kitMod(barrel, std::nullopt) == KitMod::Skip);
    CHECK(mods.kitMod(barrel, mods.entries().size()) == KitMod::Skip);
}

TEST_CASE("Mods: a search keeps the mods whose names match, and every slot")
{
    const auto mods = index();
    auto item = combatRifle();
    item.attached = { STANDARD_RECEIVER };
    const auto fit = mods.fit(item);
    const auto found = mods.find(fit, SearchQuery("long"));

    REQUIRE(slotsOf(found) == slotsOf(fit));
    CHECK(found.slots[1].mods.empty());
    CHECK(found.slots[1].attached == placeOf(mods, STANDARD_RECEIVER));
    CHECK(names(mods, found.slots[2].mods) == std::vector<std::string>{ "Long Barrel", "Long Barrel" });
    CHECK(found.count() == 2);
    CHECK(mods.find(fit, SearchQuery("")).count() == fit.count());
}

TEST_CASE("Mods: a mod is found by its plugin in any case and its form ID within it")
{
    const auto mods = index();
    const auto mine = mods.findForm("mymods.ESL", 0x001);

    REQUIRE(mine);
    CHECK(mods.entries()[*mine].formId == MY_LONG_BARREL);
    CHECK(mods.localId(mods.entries()[*mine]) == 0x001);
    CHECK(mods.findForm("Fallout4.esm", LONG_BARREL) == placeOf(mods, LONG_BARREL));
    CHECK(!mods.findForm("Fallout4.esm", 0x9999));
    CHECK(!mods.findForm("Empty.esp", LONG_BARREL));
}

TEST_CASE("Mods: a slot is named as the game names it, else from its editor ID, else by its form ID")
{
    const auto mods = index();

    CHECK(mods.slotName(RECEIVER) == "Receiver");
    CHECK(mods.slotName(BARREL) == "Barrel");
    CHECK(mods.slotName(LINING) == "Lining");
    CHECK(mods.slotName(0x999) == "00000999");
    CHECK(mods.keyword(MA_PIPE_GUN)->editorId == "ma_PipeGun");
    CHECK(!mods.keyword(0x999));
    CHECK(slotNameOf("ap_PowerArmor_TorsoMisc") == "Torso Misc");
    CHECK(slotNameOf("ap_WeaponMaterial") == "Weapon Material");
    CHECK(slotNameOf("Barrel") == "Barrel");
    CHECK(slotNameOf("ap_gun_") == "ap_gun_");
}

TEST_CASE("Mods: a slot's name from the game is passed over where it is a mod's or another slot of the item has it")
{
    const ModIndex mods(plugins(),
        { { .formId = RECEIVER, .editorId = "ap_gun_Receiver", .name = "Receiver" },
            { .formId = MUZZLE, .editorId = "ap_gun_Muzzle", .name = "No Muzzle" },
            { .formId = 0x110, .editorId = "ap_VRCP_AdjustableReceiverPosX", .name = "Adjust : X Offset" },
            { .formId = 0x111, .editorId = "ap_VRCP_AdjustableReceiverPosY", .name = "Adjust : X Offset" } },
        { { .formId = 0x2001, .name = "Standard Receiver", .attachPoint = RECEIVER },
            { .formId = 0x2002, .name = "No Muzzle", .attachPoint = MUZZLE },
            { .formId = 0x2003, .name = "Centered", .attachPoint = 0x110 },
            { .formId = 0x2004, .name = "Raised", .attachPoint = 0x111 } });
    const ModTarget both{ .slots = { RECEIVER, MUZZLE, 0x110, 0x111 } };
    const ModTarget one{ .slots = { 0x110 } };

    CHECK(mods.slotName(MUZZLE) == "Muzzle");
    CHECK(mods.slotName(0x110) == "Adjust : X Offset");
    std::vector<std::string> names;
    for (const auto& slot : mods.fit(both).slots) {
        names.push_back(slot.name);
    }
    CHECK(names == std::vector<std::string>{ "Receiver", "Muzzle", "Adjustable Receiver Pos X", "Adjustable Receiver Pos Y" });
    CHECK(mods.fit(one).slots[0].name == "Adjust : X Offset");
}

TEST_CASE("Mods: a slot no mod is listed in is left out, but Legendary")
{
    const ModIndex mods(plugins(), keywords(), { { .formId = STANDARD_RECEIVER, .name = "Standard Receiver", .attachPoint = RECEIVER, .targetKeywords = { MA_COMBAT_RIFLE } } });

    CHECK(slotsOf(mods.fit(combatRifle())) == std::vector<std::uint32_t>{ LEGENDARY, RECEIVER });
    CHECK(mods.fit(combatRifle()).slots[0].mods.empty());
}

TEST_CASE("Mods: an inert legendary effect, which changes nothing, is listed only where it is attached")
{
    auto inert = entries();
    inert.push_back({ .formId = 0x100D, .name = "Armory Description", .attachPoint = LEGENDARY, .inert = true });
    inert.push_back({ .formId = 0x100E, .name = "Plain Barrel", .attachPoint = BARREL, .targetKeywords = { MA_COMBAT_RIFLE }, .inert = true });
    const ModIndex mods(plugins(), keywords(), inert);
    auto rifle = combatRifle();

    CHECK(names(mods, mods.fit(rifle).slots[0].mods) == std::vector<std::string>{ "Instigating" });
    CHECK(names(mods, mods.fit(rifle).slots[2].mods) == std::vector<std::string>{ "Long Barrel", "Long Barrel", "Plain Barrel", "Short Barrel" });
    rifle.attached.push_back(0x100D);
    const auto attached = mods.fit(rifle);
    CHECK(names(mods, attached.slots[0].mods) == std::vector<std::string>{ "Armory Description", "Instigating" });
    CHECK(attached.slots[0].attached == placeOf(mods, 0x100D));
}
