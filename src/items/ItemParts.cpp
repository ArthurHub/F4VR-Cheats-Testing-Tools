#include "ItemParts.h"

#include <initializer_list>

namespace
{
    using namespace cheats_tools::items;

    /**
     * The bits of biped slots in an armor's slot mask, the Creation Kit's numbers: bit 0 is slot 30.
     */
    constexpr std::uint32_t slotBits(const std::initializer_list<int> slots)
    {
        std::uint32_t bits = 0;
        for (const auto slot : slots) {
            bits |= 1u << (slot - 30);
        }
        return bits;
    }

    constexpr auto BODY = slotBits({ 33 });
    // the hair, the headband and the scalp: a hat's or a helmet's
    constexpr auto HEAD = slotBits({ 30, 31, 46 });
    constexpr auto EYES = slotBits({ 47 });
    constexpr auto MOUTH = slotBits({ 48, 49 });
    constexpr auto HANDS = slotBits({ 34, 35 });
    constexpr auto NECK_AND_RING = slotBits({ 50, 51 });
    // the body's regions, each the under-armor slot and the armor slot of it: torso, arms and legs
    constexpr auto TORSO = slotBits({ 36, 41 });
    constexpr auto ARMS = slotBits({ 37, 38, 42, 43 });
    constexpr auto LEGS = slotBits({ 39, 40, 44, 45 });

    // the bits of each part after Outfits and before Other, for armor; of each part before Other, for weapons
    constexpr std::array APPAREL_BITS{ HEAD, EYES, MOUTH, HANDS, NECK_AND_RING };
    constexpr std::array ARMOR_BITS{ HEAD, TORSO, ARMS, LEGS };
    // a shotgun is a rifle too in the game's keywords, so it is found first
    constexpr std::array GUN_BITS{ weapon_traits::PISTOL, weapon_traits::SHOTGUN, weapon_traits::RIFLE };
    constexpr std::array MELEE_BITS{ weapon_traits::ONE_HANDED, weapon_traits::TWO_HANDED };
    constexpr std::array EXPLOSIVE_BITS{ weapon_traits::GRENADE, weapon_traits::MINE };
    static_assert(APPAREL_BITS.size() == APPAREL_PARTS.size() - 2 && ARMOR_BITS.size() == ARMOR_PARTS.size() - 2);
    static_assert(GUN_BITS.size() == GUN_PARTS.size() - 1 && MELEE_BITS.size() == MELEE_PARTS.size() - 1 && EXPLOSIVE_BITS.size() == EXPLOSIVE_PARTS.size() - 1);

    /**
     * Whether an armor covers the whole body: the body slot, or more than one of the torso, the arms and the legs, as
     * clothes over under-armor do. A piece of one region, both arms, is not.
     */
    constexpr bool coversBody(const std::uint32_t slots)
    {
        const int regions = ((slots & TORSO) != 0 ? 1 : 0) + ((slots & ARMS) != 0 ? 1 : 0) + ((slots & LEGS) != 0 ? 1 : 0);
        return (slots & BODY) != 0 || regions > 1;
    }

    /**
     * The place of the first of the parts' bits that the bits have, and the place after them, Other, where none.
     */
    std::size_t firstOf(const std::span<const std::uint32_t> parts, const std::uint32_t bits)
    {
        for (std::size_t part = 0; part < parts.size(); ++part) {
            if ((bits & parts[part]) != 0) {
                return part;
            }
        }
        return parts.size();
    }
}

namespace cheats_tools::items
{
    /**
     * The subgroups a group splits into, by its type and id: apparel's, every other armor group's (and the armor in no
     * group's, "other"), the ballistic and energy guns', melee weapons' and explosives'. None for the other groups.
     */
    std::optional<PartScheme> partSchemeOf(const ItemType type, const std::string_view groupId)
    {
        if (type == ItemType::Armor) {
            return groupId == "armor.apparel" ? PartScheme::Apparel : PartScheme::Armor;
        }
        if (groupId == "weapons.ballistic" || groupId == "weapons.energy") {
            return PartScheme::Guns;
        }
        if (groupId == "weapons.melee") {
            return PartScheme::Melee;
        }
        if (groupId == "weapons.explosives") {
            return PartScheme::Explosives;
        }
        return std::nullopt;
    }

    /**
     * The ids of a scheme's subgroups, in the order the list shows them.
     */
    std::span<const std::string_view> partIds(const PartScheme scheme)
    {
        switch (scheme) {
        case PartScheme::Apparel:
            return APPAREL_PARTS;
        case PartScheme::Armor:
            return ARMOR_PARTS;
        case PartScheme::Guns:
            return GUN_PARTS;
        case PartScheme::Melee:
            return MELEE_PARTS;
        default:
            return EXPLOSIVE_PARTS;
        }
    }

    /**
     * The subgroup of an item, as its place in `partIds(scheme)`: the first that fits, in the scheme's order, so an
     * outfit with a hood is an outfit, a helmet with a visor a helmet and a shotgun a shotgun. Armor goes by its biped
     * slots, Outfits first; a weapon by its traits. One that fits none is Other, the last.
     */
    std::size_t partOf(const PartScheme scheme, const ItemEntry& entry)
    {
        switch (scheme) {
        case PartScheme::Apparel:
            return coversBody(entry.slots) ? 0 : 1 + firstOf(APPAREL_BITS, entry.slots);
        case PartScheme::Armor:
            return coversBody(entry.slots) ? 0 : 1 + firstOf(ARMOR_BITS, entry.slots);
        case PartScheme::Guns:
            return firstOf(GUN_BITS, entry.traits);
        case PartScheme::Melee:
            return firstOf(MELEE_BITS, entry.traits);
        default:
            return firstOf(EXPLOSIVE_BITS, entry.traits);
        }
    }
}
