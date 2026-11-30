#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string_view>

#include "items/ItemIndex.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::items
{
    /**
     * How a group splits into subgroups: apparel in outfits, hats, eyewear and the like and other armor in helmets,
     * chest, arms and legs, by the body slots they cover; guns in pistols, shotguns and rifles, melee weapons by their
     * hands, and explosives in grenades and mines, by the weapon's traits.
     */
    enum class PartScheme : std::uint8_t
    {
        Apparel,
        Armor,
        Guns,
        Melee,
        Explosives,
    };

    /**
     * A weapon's traits, as bits of ItemEntry::traits, which the scan reads from its keywords and its weapon type.
     */
    namespace weapon_traits
    {
        inline constexpr std::uint32_t PISTOL = 1u << 0;
        inline constexpr std::uint32_t SHOTGUN = 1u << 1;
        inline constexpr std::uint32_t RIFLE = 1u << 2;
        inline constexpr std::uint32_t ONE_HANDED = 1u << 3;
        inline constexpr std::uint32_t TWO_HANDED = 1u << 4;
        inline constexpr std::uint32_t GRENADE = 1u << 5;
        inline constexpr std::uint32_t MINE = 1u << 6;
    }

    // the subgroups' ids, which the panel's texts (`items.part.<id>`) find them by, in the order the list shows them
    inline constexpr std::array<std::string_view, 7> APPAREL_PARTS{ "outfits", "hats", "eyewear", "masks", "gloves", "accessories", "other" };
    inline constexpr std::array<std::string_view, 6> ARMOR_PARTS{ "outfits", "helmets", "chest", "arms", "legs", "other" };
    inline constexpr std::array<std::string_view, 4> GUN_PARTS{ "pistols", "shotguns", "rifles", "other" };
    inline constexpr std::array<std::string_view, 3> MELEE_PARTS{ "oneHanded", "twoHanded", "other" };
    inline constexpr std::array<std::string_view, 3> EXPLOSIVE_PARTS{ "grenades", "mines", "other" };

    std::optional<PartScheme> partSchemeOf(ItemType type, std::string_view groupId);
    std::span<const std::string_view> partIds(PartScheme scheme);
    std::size_t partOf(PartScheme scheme, const ItemEntry& entry);
}
