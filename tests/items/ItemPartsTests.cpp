#include <catch2/catch_test_macros.hpp>

#include <initializer_list>
#include <string_view>

#include "items/ItemParts.h"

using namespace cheats_tools::items;

namespace
{
    /**
     * A slot mask of biped slots by the Creation Kit's numbers, as the game gives it: bit 0 is slot 30.
     */
    std::uint32_t slots(const std::initializer_list<int> numbers)
    {
        std::uint32_t mask = 0;
        for (const auto number : numbers) {
            mask |= 1u << (number - 30);
        }
        return mask;
    }

    std::string_view armorPart(const PartScheme scheme, const std::uint32_t mask)
    {
        return partIds(scheme)[partOf(scheme, ItemEntry{ .type = ItemType::Armor, .slots = mask })];
    }

    std::string_view weaponPart(const PartScheme scheme, const std::uint32_t traits)
    {
        return partIds(scheme)[partOf(scheme, ItemEntry{ .type = ItemType::Weapon, .traits = traits })];
    }
}

TEST_CASE("ItemParts: apparel by the slots the game's items cover")
{
    // the slot sets of vanilla and mod apparel, as devbench's items read them in the game
    CHECK(armorPart(PartScheme::Apparel, slots({ 33, 41, 42, 43, 44, 45 })) == "outfits"); // a lab coat
    CHECK(armorPart(PartScheme::Apparel, slots({ 33, 36, 37, 38, 39, 40 })) == "outfits"); // army fatigues
    CHECK(armorPart(PartScheme::Apparel, slots({ 30, 31, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49 })) == "outfits"); // a hazmat suit
    CHECK(armorPart(PartScheme::Apparel, slots({ 30 })) == "hats"); // a baseball cap
    CHECK(armorPart(PartScheme::Apparel, slots({ 30, 31, 46, 48, 49 })) == "hats"); // a sack hood
    CHECK(armorPart(PartScheme::Apparel, slots({ 47 })) == "eyewear"); // glasses
    CHECK(armorPart(PartScheme::Apparel, slots({ 48, 49, 50 })) == "masks"); // a bandana
    CHECK(armorPart(PartScheme::Apparel, slots({ 34, 35 })) == "gloves");
    CHECK(armorPart(PartScheme::Apparel, slots({ 51 })) == "accessories"); // a ring
    CHECK(armorPart(PartScheme::Apparel, slots({ 50 })) == "accessories"); // a collar
    CHECK(armorPart(PartScheme::Apparel, slots({ 58 })) == "other");
    CHECK(armorPart(PartScheme::Apparel, slots({ 41 })) == "other"); // a backpack
    CHECK(armorPart(PartScheme::Apparel, 0) == "other");
}

TEST_CASE("ItemParts: armor and power armor by the slots of their pieces")
{
    CHECK(armorPart(PartScheme::Armor, slots({ 30, 31, 32, 46, 47, 48, 49, 50, 52 })) == "helmets"); // a power armor helm
    CHECK(armorPart(PartScheme::Armor, slots({ 41 })) == "chest");
    CHECK(armorPart(PartScheme::Armor, slots({ 42 })) == "arms");
    CHECK(armorPart(PartScheme::Armor, slots({ 43 })) == "arms");
    CHECK(armorPart(PartScheme::Armor, slots({ 44 })) == "legs");
    CHECK(armorPart(PartScheme::Armor, slots({ 45 })) == "legs");
    // both arms are one region, the arms; the torso, the arms and the legs are an outfit
    CHECK(armorPart(PartScheme::Armor, slots({ 42, 43 })) == "arms");
    CHECK(armorPart(PartScheme::Armor, slots({ 41, 42, 43, 44, 45 })) == "outfits");
    CHECK(armorPart(PartScheme::Armor, slots({ 33, 34, 35 })) == "outfits");
    CHECK(armorPart(PartScheme::Armor, slots({ 34, 35, 51 })) == "other");
}

TEST_CASE("ItemParts: weapons by their traits")
{
    using namespace weapon_traits;
    CHECK(weaponPart(PartScheme::Guns, PISTOL) == "pistols");
    // the game's shotguns are rifles too
    CHECK(weaponPart(PartScheme::Guns, SHOTGUN | RIFLE) == "shotguns");
    CHECK(weaponPart(PartScheme::Guns, RIFLE) == "rifles");
    // a pipe gun, whose kind its mods give
    CHECK(weaponPart(PartScheme::Guns, 0) == "other");
    CHECK(weaponPart(PartScheme::Melee, ONE_HANDED) == "oneHanded");
    CHECK(weaponPart(PartScheme::Melee, TWO_HANDED) == "twoHanded");
    CHECK(weaponPart(PartScheme::Explosives, GRENADE) == "grenades");
    CHECK(weaponPart(PartScheme::Explosives, MINE) == "mines");
}

TEST_CASE("ItemParts: the groups that split, by their type and id")
{
    CHECK(partSchemeOf(ItemType::Armor, "armor.apparel") == PartScheme::Apparel);
    CHECK(partSchemeOf(ItemType::Armor, "armor.combat") == PartScheme::Armor);
    // the armor in no group
    CHECK(partSchemeOf(ItemType::Armor, "") == PartScheme::Armor);
    CHECK(partSchemeOf(ItemType::Weapon, "weapons.ballistic") == PartScheme::Guns);
    CHECK(partSchemeOf(ItemType::Weapon, "weapons.energy") == PartScheme::Guns);
    CHECK(partSchemeOf(ItemType::Weapon, "weapons.melee") == PartScheme::Melee);
    CHECK(partSchemeOf(ItemType::Weapon, "weapons.explosives") == PartScheme::Explosives);
    CHECK_FALSE(partSchemeOf(ItemType::Weapon, "weapons.heavy"));
    CHECK_FALSE(partSchemeOf(ItemType::Weapon, ""));
    CHECK_FALSE(partSchemeOf(ItemType::Aid, "aid.chems"));
}
