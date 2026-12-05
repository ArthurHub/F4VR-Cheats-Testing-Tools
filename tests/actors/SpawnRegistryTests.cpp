#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <vector>

#include "actors/SpawnRegistry.h"

using namespace cheats_tools::actors;

namespace
{
    Spawn spawn(const std::uint32_t npc, std::vector<std::uint32_t> references, const Disposition disposition = Disposition::Foe)
    {
        return { .record = npc,
            .name = "Raider",
            .plugin = "Fallout4.esm",
            .localId = npc,
            .count = static_cast<int>(references.size()),
            .disposition = disposition,
            .references = std::move(references) };
    }
}

TEST_CASE("SpawnRegistry: each spawn under the next number, in the order spawned")
{
    SpawnRegistry registry;
    CHECK(registry.add(spawn(0x100, { 0xFF000001, 0xFF000002 })) == 1);
    CHECK(registry.add(spawn(0x100, { 0xFF000003 }, Disposition::Ally)) == 2);
    REQUIRE(registry.spawns().size() == 2);
    CHECK(registry.spawns()[1].disposition == Disposition::Ally);
    CHECK(registry.referenceCount() == 3);
    REQUIRE(registry.find(2) != nullptr);
    CHECK(registry.find(2)->references == std::vector<std::uint32_t>{ 0xFF000003 });
    CHECK(registry.find(3) == nullptr);
}

TEST_CASE("SpawnRegistry: a spawn with nothing placed is not kept")
{
    SpawnRegistry registry;
    CHECK(registry.add(spawn(0x100, {})) == 0);
    CHECK(registry.spawns().empty());
    CHECK(registry.add(spawn(0x100, { 0xFF000001 })) == 1);
}

TEST_CASE("SpawnRegistry: a reference gone drops out, and a spawn left with none")
{
    SpawnRegistry registry;
    registry.add(spawn(0x100, { 0xFF000001, 0xFF000002 }));
    registry.add(spawn(0x200, { 0xFF000003 }));
    CHECK(registry.forgetGone([](const std::uint32_t reference) {
        return reference == 0xFF000001 || reference == 0xFF000003;
    }));
    REQUIRE(registry.spawns().size() == 1);
    CHECK(registry.spawns()[0].number == 1);
    CHECK(registry.spawns()[0].references == std::vector<std::uint32_t>{ 0xFF000002 });
    CHECK_FALSE(registry.forgetGone([](std::uint32_t) {
        return false;
    }));
}

TEST_CASE("SpawnRegistry: Remove takes one spawn's references, Remove spawned every one's")
{
    SpawnRegistry registry;
    registry.add(spawn(0x100, { 0xFF000001, 0xFF000002 }));
    registry.add(spawn(0x200, { 0xFF000003 }));
    registry.add(spawn(0x300, { 0xFF000004 }));

    const auto taken = registry.remove(2);
    REQUIRE(taken.has_value());
    CHECK(*taken == std::vector<std::uint32_t>{ 0xFF000003 });
    CHECK_FALSE(registry.remove(2).has_value());
    CHECK(registry.spawns().size() == 2);

    CHECK(registry.removeAll() == std::vector<std::uint32_t>{ 0xFF000001, 0xFF000002, 0xFF000004 });
    CHECK(registry.spawns().empty());
    CHECK(registry.removeAll().empty());
}

TEST_CASE("SpawnRegistry: Remove spawned keeps what it is told to keep, the frame worn")
{
    SpawnRegistry registry;
    registry.add(spawn(0x100, { 0xFF000001 }));
    auto frame = spawn(0x19DED9, { 0xFF000002 });
    frame.kind = SpawnKind::PowerArmor;
    frame.name = "T-45 power armor";
    registry.add(std::move(frame));
    registry.add(spawn(0x300, { 0xFF000003 }));

    CHECK(registry.removeAll([](const Spawn& spawn) {
        return spawn.kind == SpawnKind::PowerArmor;
    }) == std::vector<std::uint32_t>{ 0xFF000001, 0xFF000003 });
    REQUIRE(registry.spawns().size() == 1);
    CHECK(registry.spawns()[0].number == 2);
    CHECK(registry.spawns()[0].kind == SpawnKind::PowerArmor);
}

TEST_CASE("SpawnRegistry: the session's end empties it, and the numbers go on")
{
    SpawnRegistry registry;
    registry.add(spawn(0x100, { 0xFF000001 }));
    registry.clear();
    CHECK(registry.spawns().empty());
    CHECK(registry.add(spawn(0x100, { 0xFF000002 })) == 2);
}
