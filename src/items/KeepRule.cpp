#include "KeepRule.h"

namespace cheats_tools::items
{
    /**
     * Why Remove every item keeps a stack: the Pip-Boy, a quest item, an item the game does not let the player have (a
     * script's token), a holotape (mods give their configuration as one, which a tester needs again), or a power armor
     * piece worn, as removing it would break the frame the player is in. A power armor piece only carried is removed.
     * The first reason that holds, in that order.
     */
    KeepReason keepReason(const StackFacts& facts)
    {
        if (facts.pipBoy) {
            return KeepReason::PipBoy;
        }
        if (facts.quest) {
            return KeepReason::Quest;
        }
        if (!facts.playable) {
            return KeepReason::NotPlayable;
        }
        if (facts.holotape) {
            return KeepReason::Holotape;
        }
        if (facts.worn && facts.powerArmor) {
            return KeepReason::PowerArmor;
        }
        return KeepReason::None;
    }

    /**
     * The reason's name in devbench's answers and in the action's data.
     */
    std::string_view keepReasonId(const KeepReason reason)
    {
        switch (reason) {
        case KeepReason::None:
            return "none";
        case KeepReason::PipBoy:
            return "pipBoy";
        case KeepReason::Quest:
            return "quest";
        case KeepReason::NotPlayable:
            return "notPlayable";
        case KeepReason::Holotape:
            return "holotape";
        case KeepReason::PowerArmor:
            return "powerArmor";
        }
        return "?";
    }
}
