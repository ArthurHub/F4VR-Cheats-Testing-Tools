#pragma once

#include <array>
#include <cstdint>
#include <string_view>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::navigation
{
    /**
     * A test cell of the mod's table: its editor ID, which names its row and its help line's key, and the cell by its
     * plugin and local form ID.
     */
    struct TestCell
    {
        std::string_view editorId;
        std::string_view plugin;
        std::uint32_t localId = 0;
    };

    /**
     * The game's test and debug cells, by their cells: Cheat Terminal's 13 of Fallout4.esm, then the DLC's with
     * something to test against, in load order. Read from the plugins: each is an interior with a COC marker, which
     * Go's coc lands on. A cell is kept by its form, as its COC marker is not persistent and so not found while the
     * cell is not loaded.
     */
    inline constexpr std::array<TestCell, 18> TEST_CELLS{ { { "QASmoke", "Fallout4.esm", 0x1F7A9 },
        { "DebugCompanions", "Fallout4.esm", 0x275F8 },
        { "DebugJPSA", "Fallout4.esm", 0x57763 },
        { "DebugRange", "Fallout4.esm", 0x9BD2A },
        { "CTEST", "Fallout4.esm", 0x242A2 },
        { "zUnusedCave", "Fallout4.esm", 0x2B954 },
        { "zUnusedCellar02", "Fallout4.esm", 0xE1B01 },
        { "zUnusedFalloutShelter02", "Fallout4.esm", 0x15B546 },
        { "zUnusedFinancial23", "Fallout4.esm", 0x4D414 },
        { "zUnusedGrenades", "Fallout4.esm", 0xF989A },
        { "zUnusedSubwayTerminalShowcase", "Fallout4.esm", 0x102B82 },
        { "zUnusedTheater46A", "Fallout4.esm", 0xB0AA3 },
        { "zUnusedTheaterLaundromat", "Fallout4.esm", 0xA007A },
        { "testau", "DLCRobot.esm", 0x8025 },
        { "TestTony", "DLCCoast.esm", 0x8831 },
        { "RJAnglerTest", "DLCCoast.esm", 0x40D56 },
        { "TestDrewWorkshop", "DLCworkshop02.esm", 0xB7F },
        { "TestCory01", "DLCNukaWorld.esm", 0xF9A9 } } };
}
