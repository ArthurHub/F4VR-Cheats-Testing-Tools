#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "search/Search.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheat_tools_vr::items
{
    /**
     * The kind of an item, as the browser's Type list has them. Books holds the game's books and holotapes.
     */
    enum class ItemType : std::uint8_t
    {
        Weapon,
        Armor,
        Ammo,
        Aid,
        Book,
        Misc,
        Key,
    };

    inline constexpr std::array ITEM_TYPES{ ItemType::Weapon, ItemType::Armor, ItemType::Ammo, ItemType::Aid, ItemType::Book, ItemType::Misc, ItemType::Key };

    // a type's id, which the panel's texts (`items.type.<id>`) and devbench find it by, in the order of ITEM_TYPES
    inline constexpr std::array<std::string_view, ITEM_TYPES.size()> ITEM_TYPE_IDS{ "weapons", "armor", "ammo", "aid", "books", "misc", "keys" };

    inline constexpr std::string_view itemTypeId(const ItemType type)
    {
        return ITEM_TYPE_IDS[static_cast<std::size_t>(type)];
    }

    /**
     * A plugin of the load order: its file name, whether it is a light plugin, and its index in the load order, the
     * high byte of its forms' IDs, or the light plugin's own index for one.
     */
    struct ItemPlugin
    {
        std::string name;
        bool light = false;
        std::uint16_t index = 0;
    };

    /**
     * A group of items under a type, as weapons' Energy, by its id (`weapons.energy`), which the panel's texts
     * (`items.group.<id>`) and devbench find it by.
     */
    struct ItemGroupDef
    {
        std::string id;
        ItemType type = ItemType::Misc;
    };

    /**
     * An item as the game's scan gives it: its form ID in this game, its plugin (by its place in the index's plugins),
     * its type, the groups it is in (a bit for each place in the index's groups), its name in UTF-8, and whether it is
     * a round of Flying BRICKS, which All ammo then lists alone.
     */
    struct ItemEntry
    {
        std::uint32_t formId = 0;
        std::size_t plugin = 0;
        ItemType type = ItemType::Misc;
        std::uint64_t groups = 0;
        std::string name;
        bool flyingBricks = false;
    };

    /**
     * Where the browser's rows come from, its From list: every plugin, every ammo, or one plugin.
     */
    struct ItemSource
    {
        enum class Kind : std::uint8_t
        {
            AllPlugins,
            AllAmmo,
            Plugin,
        };

        Kind kind = Kind::AllPlugins;
        // the plugin's place in the index's plugins, for a plugin
        std::size_t plugin = 0;
    };

    /**
     * An entry of the browser's Type list: every type, a type, or a group of a type.
     */
    struct ItemFilter
    {
        std::optional<ItemType> type;
        // the group's place in the index's groups
        std::optional<std::size_t> group;
    };

    /**
     * Every item of the load order, built once from the game's scan, and what the item browser asks of it: the sources
     * and the Type list, how many items each pair has, and the items of a source and a filter that match a query. Items
     * are kept sorted by name, so each of these is in name order. Places in it are stable for its life.
     */
    class ItemIndex
    {
    public:
        static constexpr std::size_t MAX_GROUPS = 64;

        // an empty index, of a game whose items have not been read
        ItemIndex() = default;
        ItemIndex(std::vector<ItemPlugin> plugins, std::vector<ItemGroupDef> groups, std::vector<ItemEntry> entries);

        [[nodiscard]] const std::vector<ItemPlugin>& plugins() const
        {
            return _plugins;
        }

        [[nodiscard]] const std::vector<ItemGroupDef>& groups() const
        {
            return _groups;
        }

        [[nodiscard]] const std::vector<ItemEntry>& entries() const
        {
            return _entries;
        }

        [[nodiscard]] const std::vector<ItemSource>& sources() const
        {
            return _sources;
        }

        [[nodiscard]] const std::vector<ItemFilter>& filters() const
        {
            return _filters;
        }

        [[nodiscard]] std::uint32_t localId(const ItemEntry& entry) const;
        [[nodiscard]] bool isIn(const ItemEntry& entry, std::size_t source, std::size_t filter) const;
        [[nodiscard]] std::size_t count(std::size_t source, std::size_t filter) const;
        [[nodiscard]] std::vector<std::size_t> find(std::size_t source, std::size_t filter, const search::SearchQuery& query) const;
        [[nodiscard]] std::optional<std::size_t> findForm(std::string_view plugin, std::uint32_t localId) const;
        [[nodiscard]] std::optional<std::size_t> sourceById(std::string_view id) const;
        [[nodiscard]] std::optional<std::size_t> filterById(std::string_view id) const;
        [[nodiscard]] std::string filterId(std::size_t filter) const;

    private:
        std::vector<ItemPlugin> _plugins;
        std::vector<ItemGroupDef> _groups;
        std::vector<ItemEntry> _entries;
        std::vector<search::FoldedName> _names;
        std::vector<ItemSource> _sources;
        std::vector<ItemFilter> _filters;
        // how many items each source has of each filter, a row of filters per source
        std::vector<std::size_t> _counts;
        bool _flyingBricks = false;
    };
}
