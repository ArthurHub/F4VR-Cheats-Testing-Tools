#include <catch2/catch_test_macros.hpp>

#include "items/GameText.h"

using cheat_tools_vr::items::gameTextToUtf8;

TEST_CASE("GameText: UTF-8 stays as it is")
{
    CHECK(gameTextToUtf8("Laser Gun") == "Laser Gun");
    CHECK(gameTextToUtf8("Caf\xC3\xA9") == "Caf\xC3\xA9");
    CHECK(gameTextToUtf8("").empty());
}

TEST_CASE("GameText: anything else is read as Windows-1252")
{
    // é in Latin-1's upper half, and the right single quote and the euro sign of its 0x80 to 0x9F
    CHECK(gameTextToUtf8("Caf\xE9") == "Caf\xC3\xA9");
    CHECK(gameTextToUtf8("Grognak\x92s") == "Grognak\xE2\x80\x99s");
    CHECK(gameTextToUtf8("\x80") == "\xE2\x82\xAC");
    // a lead byte cut short is no UTF-8
    CHECK(gameTextToUtf8("a\xC3") == "a\xC3\x83");
}
