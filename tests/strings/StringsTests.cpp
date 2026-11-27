#include <catch2/catch_test_macros.hpp>

#include <string>

#include "strings/Strings.h"

using namespace cheat_tools_vr::strings;

namespace
{
    /**
     * UTF-8 text as a UTF-16 LE file with its BOM, for the code points this test uses (the BMP and one pair).
     */
    std::string asUtf16Le(const std::u16string& text)
    {
        std::string bytes = "\xFF\xFE";
        for (const auto unit : text) {
            bytes += static_cast<char>(unit & 0xFF);
            bytes += static_cast<char>(unit >> 8);
        }
        return bytes;
    }
}

TEST_CASE("Strings: a key gives its text, and a missing key shows as its token")
{
    Strings strings;
    strings.addFile("$panel.title\tCHEATS AND TESTING\r\n$frontPage.resetAll\tReset all\n");

    CHECK(strings.size() == 2);
    CHECK(strings.get("panel.title") == "CHEATS AND TESTING");
    CHECK(strings.get("frontPage.resetAll") == "Reset all");
    CHECK(strings.has("panel.title"));
    CHECK_FALSE(strings.has("panel.none"));
    CHECK(strings.get("panel.none") == "$panel.none");
}

TEST_CASE("Strings: lines that are not a token and a text are skipped, and the first text of a token is kept")
{
    Strings strings;
    strings.addFile(
        "\n"
        "no token\there\n"
        "$noTab\n"
        "$\tno name\n"
        "$kept\tfirst\n"
        "$kept\tsecond\n"
        "$empty\t\n"
        "$last\tno newline");

    CHECK(strings.size() == 3);
    CHECK(strings.get("kept") == "first");
    CHECK(strings.get("empty").empty());
    CHECK(strings.get("last") == "no newline");
}

TEST_CASE("Strings: a UTF-16 file, as the game's, and a UTF-8 one with its BOM read the same")
{
    Strings utf16;
    utf16.addFile(asUtf16Le(u"$items.added\tAdded 25 × Stimpak\r\n$test.pair\t\U0001F600\r\n"));
    Strings utf8;
    utf8.addFile("\xEF\xBB\xBF$items.added\tAdded 25 \xC3\x97 Stimpak\n");

    CHECK(utf16.get("items.added") == "Added 25 \xC3\x97 Stimpak");
    CHECK(utf16.get("test.pair") == "\xF0\x9F\x98\x80");
    CHECK(utf8.get("items.added") == "Added 25 \xC3\x97 Stimpak");
}

TEST_CASE("Strings: format puts the arguments in, and shows a text that does not fit them as written")
{
    Strings strings;
    strings.addFile(
        "$items.added\tAdded {} \xC3\x97 {}.\n"
        "$items.reordered\t{1}: {0} added.\n"
        "$items.broken\tAdded {} of {.\n");

    CHECK(strings.format("items.added", 25, "Stimpak") == "Added 25 \xC3\x97 Stimpak.");
    CHECK(strings.format("items.reordered", 25, "Stimpak") == "Stimpak: 25 added.");
    CHECK(strings.format("items.broken", 25) == "Added {} of {.");
    CHECK(strings.format("items.none", 25) == "$items.none");
}

TEST_CASE("Strings: a lone surrogate becomes the replacement character")
{
    CHECK(decodeTextFile(asUtf16Le(std::u16string(1, u'\xD800') + u"a")) ==
          "\xEF\xBF\xBD"
          "a");
}
