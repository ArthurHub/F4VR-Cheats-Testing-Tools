#pragma once

#include <cstdint>
#include <string>
#include <string_view>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::items
{
    /**
     * Why Remove every item keeps a stack of the player's inventory, or None when it removes it.
     */
    enum class KeepReason : std::uint8_t
    {
        None,
        PipBoy,
        Quest,
        NotPlayable,
        Holotape,
        PowerArmor,
    };

    /**
     * What the keep rule reads of a stack, as the game has it.
     */
    struct StackFacts
    {
        bool pipBoy = false;
        bool quest = false;
        bool playable = true;
        bool holotape = false;
        bool worn = false;
        bool powerArmor = false;
    };

    /**
     * A stack of the player's inventory as devbench's `inventory` lists it: its item's name, plugin, form ID within the
     * plugin and record type, its count, whether it is worn, and why Remove every item keeps it.
     */
    struct ListedStack
    {
        std::string name;
        std::string plugin;
        std::uint32_t localId = 0;
        std::string type;
        std::uint32_t count = 0;
        bool worn = false;
        KeepReason keep = KeepReason::None;
    };

    KeepReason keepReason(const StackFacts& facts);
    std::string_view keepReasonId(KeepReason reason);
}
