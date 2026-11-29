#include <catch2/catch_test_macros.hpp>

#include "strings/EmbeddedStrings.h"
#include "strings/Strings.h"

// The mod's English texts as they ship: data/strings/CheatsToolsFO4_en.txt, embedded in this executable as in the DLL.

TEST_CASE("EmbeddedStrings: the shipped English texts load")
{
    using namespace cheats_tools::strings;

    loadEmbeddedStrings();

    CHECK(g_strings.size() > 0);
    CHECK(g_strings.get("panel.title") == "CHEATS & TOOLS");
}
