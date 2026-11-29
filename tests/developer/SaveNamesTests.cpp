#include <catch2/catch_test_macros.hpp>

#include "areas/developer/SaveNames.h"

using namespace cheats_tools::areas::developer;

TEST_CASE("SaveNames: a name loses what a file name cannot hold, and its spaces at the ends")
{
    CHECK(cleanSaveName("Before Remove every item 14-32-05") == "Before Remove every item 14-32-05");
    CHECK(cleanSaveName(R"( My "best": a/b\c*?<>|  )") == "My best abc");
    CHECK(cleanSaveName("tab\there") == "tabhere");
    CHECK(cleanSaveName(R"( "?" )").empty());
}

TEST_CASE("SaveNames: a timed name has the time with dashes")
{
    CHECK(timedSaveName("Cheats and Tools", 9, 5, 3) == "Cheats and Tools 09-05-03");
    CHECK(timedSaveName("Before Remove every item", 14, 32, 5) == "Before Remove every item 14-32-05");
}
