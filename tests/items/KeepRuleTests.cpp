#include <catch2/catch_test_macros.hpp>

#include "items/KeepRule.h"

using namespace cheats_tools::items;

TEST_CASE("KeepRule: a plain stack is removed, worn or not")
{
    CHECK(keepReason({}) == KeepReason::None);
    CHECK(keepReason({ .worn = true }) == KeepReason::None);
}

TEST_CASE("KeepRule: keeps the Pip-Boy, quest items and items the player cannot have")
{
    CHECK(keepReason({ .pipBoy = true }) == KeepReason::PipBoy);
    CHECK(keepReason({ .quest = true }) == KeepReason::Quest);
    CHECK(keepReason({ .playable = false }) == KeepReason::NotPlayable);
    // the first reason that holds
    CHECK(keepReason({ .pipBoy = true, .quest = true, .playable = false }) == KeepReason::PipBoy);
    CHECK(keepReason({ .quest = true, .playable = false }) == KeepReason::Quest);
}

TEST_CASE("KeepRule: keeps every holotape")
{
    CHECK(keepReason({ .holotape = true }) == KeepReason::Holotape);
    CHECK(keepReason({ .quest = true, .holotape = true }) == KeepReason::Quest);
}

TEST_CASE("KeepRule: keeps a power armor piece only while worn")
{
    CHECK(keepReason({ .worn = true, .powerArmor = true }) == KeepReason::PowerArmor);
    CHECK(keepReason({ .powerArmor = true }) == KeepReason::None);
}

TEST_CASE("KeepRule: each reason has its name")
{
    CHECK(keepReasonId(KeepReason::None) == "none");
    CHECK(keepReasonId(KeepReason::PipBoy) == "pipBoy");
    CHECK(keepReasonId(KeepReason::Quest) == "quest");
    CHECK(keepReasonId(KeepReason::NotPlayable) == "notPlayable");
    CHECK(keepReasonId(KeepReason::Holotape) == "holotape");
    CHECK(keepReasonId(KeepReason::PowerArmor) == "powerArmor");
}
