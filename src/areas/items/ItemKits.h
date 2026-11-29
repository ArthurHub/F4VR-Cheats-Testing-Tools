#pragma once

#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

namespace cheats_tools::areas::items
{
    /**
     * An item of a kit: its plugin's file name, its form ID within that plugin, and how many.
     */
    struct KitItem
    {
        std::string plugin;
        std::uint32_t localId = 0;
        int count = 1;
    };

    /**
     * An item kit: a named set of items that Bulk adds adds in one go.
     */
    struct ItemKit
    {
        std::string name;
        std::vector<KitItem> items;
    };

    /**
     * What a read of the kits file gave: the kits in its order, how many kits and items it left out for missing what
     * they need, and what was wrong where the file is not TOML or cannot be read, with no kits then.
     */
    struct KitsRead
    {
        std::vector<ItemKit> kits;
        int skipped = 0;
        std::string error;
    };

    KitsRead parseKits(std::string_view text);
    KitsRead readKits(const std::filesystem::path& file);
}
