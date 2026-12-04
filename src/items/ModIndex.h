#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "items/ItemIndex.h"
#include "search/Search.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::items
{
    // the editor ID of the attach point of the legendary effects, the slot an item has one in
    inline constexpr std::string_view LEGENDARY_ATTACH_POINT = "ap_Legendary";

    /**
     * A keyword that an object mod or an item names, by its form ID: its editor ID, and for an attach point the name
     * the workbench gives its slot, empty where the game keeps none (slotNameOf makes one from the editor ID).
     */
    struct ModKeyword
    {
        std::uint32_t formId = 0;
        std::string editorId;
        std::string name;
    };

    /**
     * An object mod as the game's scan gives it: its form ID, its plugin (by its place in the index's plugins), the kind
     * of item it goes on (a weapon or an armor), its name in UTF-8, empty for a mod the workbench does not name, its attach
     * point (the slot it goes in, a keyword's form ID, 0 for none), its attach parents (the slots it opens), its target
     * keywords (an item needs every one of them, `ma_*`; none fits any item), its loose item (the misc item the workbench
     * gives back, 0 for none), and whether it is inert: it has no property, so it changes nothing on the item, as Sim
     * Settlements 2's descriptions on the legendary slot. Whether it is a legendary effect the index sets, from its
     * attach point.
     */
    struct ModEntry
    {
        std::uint32_t formId = 0;
        std::size_t plugin = 0;
        ItemType kind = ItemType::Weapon;
        std::string name;
        std::uint32_t attachPoint = 0;
        std::vector<std::uint32_t> attachParents;
        std::vector<std::uint32_t> targetKeywords;
        std::uint32_t looseItem = 0;
        bool inert = false;
        bool legendary = false;
    };

    /**
     * An item the index is asked what fits: its kind, its record's attach parent slots in the record's order, its
     * keywords (its instance's where it has its own, which its mods change, else its record's), and the form IDs of the
     * mods attached to it, in the order they were attached.
     */
    struct ModTarget
    {
        ItemType kind = ItemType::Weapon;
        std::vector<std::uint32_t> slots;
        std::vector<std::uint32_t> keywords;
        std::vector<std::uint32_t> attached;
    };

    /**
     * A slot of an item and the mods that fit it, by their places in the index, by name: its attach point, its name as
     * the panel shows it, whether it is the legendary slot, and the mod attached in it now, named or not, which is listed
     * with the others where it has a name, whether or not it fits.
     */
    struct ModSlot
    {
        std::uint32_t attachPoint = 0;
        std::string name;
        bool legendary = false;
        std::vector<std::size_t> mods;
        std::optional<std::size_t> attached;
    };

    /**
     * What fits an item, a section per slot: Legendary first where the item has it, then its other slots in its order
     * that list a mod.
     */
    struct ModFit
    {
        std::vector<ModSlot> slots;

        [[nodiscard]] std::size_t count() const;
    };

    /**
     * What a kit does with one of an item's mods, as it builds a copy of the item mod by mod: attach it, find it on the
     * copy already (the item's default build has it), or skip it.
     */
    enum class KitMod : std::uint8_t
    {
        Attach,
        Attached,
        Skip,
    };

    std::string slotNameOf(std::string_view editorId);

    /**
     * Every object mod of the load order that goes on a weapon or an armor, built once from the game's scan, and what
     * fits an item by the workbench's rule without its recipe (Mod::CanBeUsedOnForm): a mod of the item's kind whose
     * attach point is one of the item's open slots and whose every target keyword the item has, or that has none. Mods are kept sorted by
     * name, then load order, then form ID, so each slot's are in that order. A mod with no name is kept, for the slots
     * it opens and to know it attached, and never listed. Places in it are stable for its life.
     */
    class ModIndex
    {
    public:
        // an empty index, of a game whose mods have not been read
        ModIndex() = default;
        ModIndex(std::vector<ItemPlugin> plugins, std::vector<ModKeyword> keywords, std::vector<ModEntry> entries);

        [[nodiscard]] const std::vector<ItemPlugin>& plugins() const
        {
            return _plugins;
        }

        [[nodiscard]] const std::vector<ModKeyword>& keywords() const
        {
            return _keywords;
        }

        [[nodiscard]] const std::vector<ModEntry>& entries() const
        {
            return _entries;
        }

        [[nodiscard]] std::vector<std::uint32_t> openSlots(const ModTarget& item) const;
        [[nodiscard]] bool fits(std::size_t place, const ModTarget& item) const;
        [[nodiscard]] ModFit fit(const ModTarget& item) const;
        [[nodiscard]] ModFit find(const ModFit& fit, const search::SearchQuery& query) const;
        [[nodiscard]] ModTarget withAttached(const ModTarget& item, std::size_t place) const;
        [[nodiscard]] KitMod kitMod(const ModTarget& item, std::optional<std::size_t> place) const;
        [[nodiscard]] std::uint32_t localId(const ModEntry& entry) const;
        [[nodiscard]] std::optional<std::size_t> findForm(std::string_view plugin, std::uint32_t localId) const;
        [[nodiscard]] std::optional<std::size_t> findFormId(std::uint32_t formId) const;
        [[nodiscard]] const ModKeyword* keyword(std::uint32_t formId) const;
        [[nodiscard]] std::string slotName(std::uint32_t attachPoint) const;

    private:
        [[nodiscard]] bool fitsOpen(const ModEntry& mod, const ModTarget& item, const std::vector<std::uint32_t>& open) const;

        std::vector<ItemPlugin> _plugins;
        std::vector<ModKeyword> _keywords;
        std::vector<ModEntry> _entries;
        // each mod's name as the search folds it
        std::vector<search::FoldedName> _names;
        std::unordered_map<std::uint32_t, std::size_t> _keywordPlace;
        std::unordered_map<std::uint32_t, std::size_t> _formPlace;
        // the legendary slot's attach point, 0 where the load order has none
        std::uint32_t _legendaryPoint = 0;
    };
}
