#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <string>

#include "areas/navigation/BookmarksFile.h"

using namespace cheats_tools::areas::navigation;
using cheats_tools::navigation::Bookmark;

TEST_CASE("BookmarksFile: each [[bookmark]] in the file's order, with its place, position, heading and time")
{
    const auto read = parseBookmarks(R"(
[[bookmark]]
name = "Corvega roof"
plugin = "Fallout4.esm"
form = 0x00003C
place = "Corvega Assembly Plant"
x = -6012.5
y = 3044.25
z = 1210
heading = 92.5
saved = "2026-11-28T09:41:00"

[[bookmark]]
name = "Lab"
plugin = "MyMod.esl"
form = 0x801
x = 1.0
y = 2.0
z = 3.0
)");

    CHECK(read.error.empty());
    CHECK(read.skipped == 0);
    REQUIRE(read.bookmarks.size() == 2);
    const auto& roof = read.bookmarks[0];
    CHECK(roof.name == "Corvega roof");
    CHECK(roof.plugin == "Fallout4.esm");
    CHECK(roof.localId == 0x3C);
    CHECK(roof.place == "Corvega Assembly Plant");
    CHECK(roof.x == Catch::Approx(-6012.5f));
    CHECK(roof.y == Catch::Approx(3044.25f));
    // an integer is read as a float
    CHECK(roof.z == Catch::Approx(1210.0f));
    CHECK(roof.heading == Catch::Approx(92.5f));
    CHECK(roof.saved == "2026-11-28T09:41:00");
    CHECK(read.bookmarks[1].localId == 0x801);
    CHECK(read.bookmarks[1].place.empty());
    CHECK(read.bookmarks[1].heading == Catch::Approx(0.0f));
}

TEST_CASE("BookmarksFile: one missing what it needs, or with a name taken before it, is left out and counted")
{
    const auto read = parseBookmarks(R"(
[[bookmark]]
name = "Good"
plugin = "Fallout4.esm"
form = 0x3C
x = 0
y = 0
z = 0

[[bookmark]]
name = "GOOD"
plugin = "Fallout4.esm"
form = 0x3C
x = 0
y = 0
z = 0

[[bookmark]]
plugin = "Fallout4.esm"
form = 0x3C
x = 0
y = 0
z = 0

[[bookmark]]
name = "No position"
plugin = "Fallout4.esm"
form = 0x3C

[[bookmark]]
name = "Form too big"
plugin = "Fallout4.esm"
form = 0x1000000
x = 0
y = 0
z = 0
)");

    CHECK(read.error.empty());
    REQUIRE(read.bookmarks.size() == 1);
    CHECK(read.bookmarks[0].name == "Good");
    CHECK(read.skipped == 4);
}

TEST_CASE("BookmarksFile: written, a name with quotes and a backslash reads back as it was")
{
    const std::vector<Bookmark> bookmarks{ { .name = R"(The "Castle" \ walls)",
                                               .plugin = "Fallout4.esm",
                                               .localId = 0x3C,
                                               .place = "The Castle",
                                               .x = 1.234f,
                                               .y = -5.0f,
                                               .z = 100.0f,
                                               .heading = 359.999f,
                                               .saved = "2026-11-28T09:41:00" },
        { .name = "Nuka-Town market", .plugin = "DLCNukaWorld.esm", .localId = 0x2B4D, .x = 10.0f, .y = 20.0f, .z = 30.0f, .saved = "2026-11-29T10:00:00" } };

    const auto text = bookmarksText(bookmarks);
    CHECK(text.find("form = 0x00003C") != std::string::npos);
    CHECK(text.find("x = 1.23\n") != std::string::npos);

    const auto read = parseBookmarks(text);
    CHECK(read.error.empty());
    REQUIRE(read.bookmarks.size() == 2);
    CHECK(read.bookmarks[0].name == bookmarks[0].name);
    CHECK(read.bookmarks[0].place == "The Castle");
    CHECK(read.bookmarks[0].x == Catch::Approx(1.23f));
    CHECK(read.bookmarks[0].heading == Catch::Approx(360.0f));
    CHECK(read.bookmarks[1].plugin == "DLCNukaWorld.esm");
    CHECK(read.bookmarks[1].localId == 0x2B4D);
    CHECK(read.bookmarks[1].saved == "2026-11-29T10:00:00");
}
