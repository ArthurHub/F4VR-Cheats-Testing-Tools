#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include "files/ModFiles.h"

using namespace cheats_tools::files;

namespace
{
    /**
     * A folder of its own in the temp folder, emptied first.
     */
    std::filesystem::path freshFolder(const std::string& name)
    {
        const auto folder = std::filesystem::temp_directory_path() / "CheatsToolsFO4VR-tests" / name;
        std::filesystem::remove_all(folder);
        return folder;
    }

    std::string textOf(const std::filesystem::path& file)
    {
        std::ifstream stream(file, std::ios::binary);
        std::stringstream text;
        text << stream.rdbuf();
        return text.str();
    }
}

TEST_CASE("ModFiles: a missing file reads as empty text, or has the defaults written to it first")
{
    const auto folder = freshFolder("mod-files-missing");

    const auto none = readModFile(folder / "Kept.toml");
    CHECK(none.text.empty());
    CHECK(none.error.empty());
    CHECK_FALSE(none.wroteDefaults);
    CHECK_FALSE(std::filesystem::exists(folder / "Kept.toml"));

    const auto shipped = readModFile(folder / "Shipped.toml", "[[kit]]\nname = \"Starter\"\n");
    CHECK(shipped.wroteDefaults);
    CHECK(shipped.text == "[[kit]]\nname = \"Starter\"\n");
    CHECK(textOf(folder / "Shipped.toml") == shipped.text);

    // once written, the file is read as it is, a hand edit kept
    std::ofstream(folder / "Shipped.toml", std::ios::binary) << "edited";
    const auto again = readModFile(folder / "Shipped.toml", "defaults");
    CHECK_FALSE(again.wroteDefaults);
    CHECK(again.text == "edited");
}

TEST_CASE("ModFiles: a file that cannot be read says so by its name")
{
    const auto folder = freshFolder("mod-files-unreadable");
    // a folder by the file's name exists but cannot be read as a file
    std::filesystem::create_directories(folder / "Bookmarks.toml");

    const auto read = readModFile(folder / "Bookmarks.toml");

    CHECK(read.error == "Bookmarks.toml cannot be read");
    CHECK(read.text.empty());
}

TEST_CASE("ModFiles: a write replaces the file whole and leaves no temporary file")
{
    const auto folder = freshFolder("mod-files-write");
    const auto file = folder / "Favorites.toml";

    CHECK(writeModFile(file, "first").empty());
    CHECK(writeModFile(file, "second").empty());

    CHECK(textOf(file) == "second");
    CHECK_FALSE(std::filesystem::exists(folder / "Favorites.toml.tmp"));
}

TEST_CASE("ModFiles: a write that cannot replace the file says so, and leaves what was there")
{
    const auto folder = freshFolder("mod-files-blocked");
    // a folder by the file's name cannot be replaced by a file
    std::filesystem::create_directories(folder / "Favorites.toml" / "inside");

    CHECK(writeModFile(folder / "Favorites.toml", "text") == "Favorites.toml cannot be replaced");
    CHECK(std::filesystem::is_directory(folder / "Favorites.toml"));
    CHECK_FALSE(std::filesystem::exists(folder / "Favorites.toml.tmp"));
}
