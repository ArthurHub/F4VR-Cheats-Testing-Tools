#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

#include "navigation/Bookmarks.h"

namespace cheats_tools::areas::navigation
{
    // the bookmarks file's name, in the mod's folder under Mods_Config
    inline constexpr auto BOOKMARKS_FILE = "Bookmarks.toml";

    cheats_tools::navigation::BookmarksRead parseBookmarks(std::string_view text);
    std::string bookmarksText(const std::vector<cheats_tools::navigation::Bookmark>& bookmarks);
    cheats_tools::navigation::BookmarksRead readBookmarks(const std::filesystem::path& file);
    std::string writeBookmarks(const std::filesystem::path& file, const std::vector<cheats_tools::navigation::Bookmark>& bookmarks);
}
