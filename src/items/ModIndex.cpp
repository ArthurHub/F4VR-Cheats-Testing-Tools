#include "ModIndex.h"

#include <algorithm>
#include <format>
#include <numeric>
#include <ranges>
#include <tuple>
#include <utility>

namespace
{
    /**
     * Whether two names are the same with no regard to the case of ASCII, as Windows compares plugin file names and the
     * game compares editor IDs.
     */
    bool sameIgnoringCase(const std::string_view a, const std::string_view b)
    {
        const auto lower = [](const char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 0x20) : c;
        };
        return a.size() == b.size() && std::ranges::equal(a, b, {}, lower, lower);
    }

    bool contains(const std::vector<std::uint32_t>& list, const std::uint32_t value)
    {
        return std::ranges::find(list, value) != list.end();
    }
}

namespace cheats_tools::items
{
    /**
     * How many mods every slot lists.
     */
    std::size_t ModFit::count() const
    {
        std::size_t count = 0;
        for (const auto& slot : slots) {
            count += slot.mods.size();
        }
        return count;
    }

    /**
     * A slot's name made from its attach point's editor ID, for one the game names nothing: its last part after an
     * underscore, as words ("ap_gun_Barrel" is "Barrel", "ap_PowerArmor_TorsoMisc" "Torso Misc"). An editor ID that
     * ends with an underscore is taken whole.
     */
    std::string slotNameOf(const std::string_view editorId)
    {
        auto part = editorId;
        if (const auto underscore = editorId.rfind('_'); underscore != std::string_view::npos && underscore + 1 < editorId.size()) {
            part = editorId.substr(underscore + 1);
        }
        return search::identifierWords(part);
    }

    /**
     * Builds the index from the game's scan: the plugins in load order, the keywords the mods and the items name, and the
     * mods in any order. A mod of a plugin the list does not have, or of a kind other than a weapon or an armor, is left
     * out. A mod is a legendary effect where its attach point is the keyword `ap_Legendary`.
     */
    ModIndex::ModIndex(std::vector<ItemPlugin> plugins, std::vector<ModKeyword> keywords, std::vector<ModEntry> entries)
        : _plugins(std::move(plugins)),
          _keywords(std::move(keywords))
    {
        for (std::size_t place = 0; place < _keywords.size(); ++place) {
            _keywordPlace.emplace(_keywords[place].formId, place);
            if (_legendaryPoint == 0 && sameIgnoringCase(_keywords[place].editorId, LEGENDARY_ATTACH_POINT)) {
                _legendaryPoint = _keywords[place].formId;
            }
        }

        std::erase_if(entries, [this](const ModEntry& entry) {
            return entry.plugin >= _plugins.size() || (entry.kind != ItemType::Weapon && entry.kind != ItemType::Armor);
        });
        std::vector<search::FoldedName> names;
        names.reserve(entries.size());
        for (auto& entry : entries) {
            entry.legendary = entry.attachPoint != 0 && entry.attachPoint == _legendaryPoint;
            names.emplace_back(entry.name);
        }

        // in name order as the search folds it, the same name in load order, then by form ID
        std::vector<std::size_t> order(entries.size());
        std::iota(order.begin(), order.end(), std::size_t{ 0 });
        std::ranges::sort(order, [&](const std::size_t a, const std::size_t b) {
            return std::tie(names[a].text(), entries[a].plugin, entries[a].formId) < std::tie(names[b].text(), entries[b].plugin, entries[b].formId);
        });
        _entries.reserve(entries.size());
        _names.reserve(entries.size());
        for (const auto place : order) {
            _formPlace.emplace(entries[place].formId, _entries.size());
            _entries.push_back(std::move(entries[place]));
            _names.push_back(std::move(names[place]));
        }
    }

    /**
     * An item's open slots: its record's, in the record's order, then those each mod attached to it opens, in the order
     * they were attached, each once. A mod attached that the index does not have opens none.
     */
    std::vector<std::uint32_t> ModIndex::openSlots(const ModTarget& item) const
    {
        std::vector<std::uint32_t> open;
        const auto add = [&open](const std::uint32_t slot) {
            if (slot != 0 && !contains(open, slot)) {
                open.push_back(slot);
            }
        };
        std::ranges::for_each(item.slots, add);
        for (const auto formId : item.attached) {
            if (const auto place = findFormId(formId)) {
                std::ranges::for_each(_entries[*place].attachParents, add);
            }
        }
        return open;
    }

    /**
     * Whether a mod fits an item with the open slots given, as the game's Mod::CanBeUsedOnForm tests it: of the item's
     * kind, its attach point one of them, and every one of its target keywords the item's.
     */
    bool ModIndex::fitsOpen(const ModEntry& mod, const ModTarget& item, const std::vector<std::uint32_t>& open) const
    {
        if (mod.kind != item.kind || mod.attachPoint == 0 || !contains(open, mod.attachPoint)) {
            return false;
        }
        return std::ranges::all_of(mod.targetKeywords, [&item](const std::uint32_t keyword) {
            return contains(item.keywords, keyword);
        });
    }

    /**
     * Whether the mod at a place fits an item as it is now, by the workbench's rule, named or not. False for a place out
     * of range.
     */
    bool ModIndex::fits(const std::size_t place, const ModTarget& item) const
    {
        return place < _entries.size() && fitsOpen(_entries[place], item, openSlots(item));
    }

    /**
     * What fits an item, a slot per open slot: the legendary slot first, then the others in their order that list a mod.
     * Each lists, by name, the named mods that fit it, and the one attached in it, the last attached there, whether it
     * fits or not; an inert legendary effect, which changes nothing, only where it is attached. A slot is named by
     * slotName, unless another slot listed has the game's name too (a mod's seven "Adjust : X Offset"), when both are
     * named by their editor IDs.
     */
    ModFit ModIndex::fit(const ModTarget& item) const
    {
        const auto open = openSlots(item);
        ModFit fit;
        if (_legendaryPoint != 0 && contains(open, _legendaryPoint)) {
            fit.slots.push_back({ .attachPoint = _legendaryPoint, .legendary = true });
        }
        for (const auto slot : open) {
            if (slot != _legendaryPoint) {
                fit.slots.push_back({ .attachPoint = slot });
            }
        }
        const auto slotOf = [&fit](const std::uint32_t attachPoint) -> ModSlot* {
            const auto found = std::ranges::find(fit.slots, attachPoint, &ModSlot::attachPoint);
            return found == fit.slots.end() ? nullptr : &*found;
        };
        for (const auto formId : item.attached) {
            if (const auto place = findFormId(formId)) {
                if (auto* slot = slotOf(_entries[*place].attachPoint)) {
                    slot->attached = *place;
                }
            }
        }
        for (std::size_t place = 0; place < _entries.size(); ++place) {
            const auto& mod = _entries[place];
            auto* slot = mod.name.empty() ? nullptr : slotOf(mod.attachPoint);
            if (slot && (slot->attached == place || (!(mod.legendary && mod.inert) && fitsOpen(mod, item, open)))) {
                slot->mods.push_back(place);
            }
        }
        std::erase_if(fit.slots, [](const ModSlot& slot) {
            return !slot.legendary && slot.mods.empty();
        });
        for (auto& slot : fit.slots) {
            slot.name = slotName(slot.attachPoint);
            const auto* own = keyword(slot.attachPoint);
            const bool shared = own && std::ranges::any_of(fit.slots, [&](const ModSlot& other) {
                const auto* theirs = other.attachPoint != slot.attachPoint ? keyword(other.attachPoint) : nullptr;
                return theirs && theirs->name == slot.name;
            });
            if (shared) {
                slot.name = slotNameOf(own->editorId);
            }
        }
        return fit;
    }

    /**
     * The mods of a fit whose names match a query, every word of it starting a word of the name, each slot kept with the
     * ones it has left, and its attached mod. An empty query keeps every mod.
     */
    ModFit ModIndex::find(const ModFit& fit, const search::SearchQuery& query) const
    {
        auto found = fit;
        if (query.empty()) {
            return found;
        }
        for (auto& slot : found.slots) {
            std::erase_if(slot.mods, [&](const std::size_t place) {
                return place >= _names.size() || !search::matchesName(query, _names[place]);
            });
        }
        return found;
    }

    /**
     * An item as it is once the mod at a place is attached, as the workbench attaches one: in place of the mod attached
     * at its attach point, and without the mods left in a slot that no longer opens (the muzzle of a barrel replaced by
     * one with no muzzle). The item as it was for a place out of range.
     */
    ModTarget ModIndex::withAttached(const ModTarget& item, const std::size_t place) const
    {
        auto attached = item;
        if (place >= _entries.size()) {
            return attached;
        }
        const auto attachPoint = _entries[place].attachPoint;
        std::erase_if(attached.attached, [&](const std::uint32_t formId) {
            const auto other = findFormId(formId);
            return other && _entries[*other].attachPoint == attachPoint;
        });
        attached.attached.push_back(_entries[place].formId);
        // a mod dropped can close a slot that another opened, so until none is
        for (bool dropped = true; dropped;) {
            const auto open = openSlots(attached);
            dropped = std::erase_if(attached.attached, [&](const std::uint32_t formId) {
                const auto other = findFormId(formId);
                return other && !contains(open, _entries[*other].attachPoint);
            }) > 0;
        }
        return attached;
    }

    /**
     * What a kit does with a mod of its item on a copy as built so far: Attached where the copy has it, Attach where it
     * fits the copy now (so a part goes on before a mod of the slot it opens), else Skip, as for a mod not in the load
     * order (no place).
     */
    KitMod ModIndex::kitMod(const ModTarget& item, const std::optional<std::size_t> place) const
    {
        if (!place || *place >= _entries.size()) {
            return KitMod::Skip;
        }
        if (contains(item.attached, _entries[*place].formId)) {
            return KitMod::Attached;
        }
        return fits(*place, item) ? KitMod::Attach : KitMod::Skip;
    }

    /**
     * A mod's form ID within its plugin: the low 12 bits for a light plugin, else the low 24.
     */
    std::uint32_t ModIndex::localId(const ModEntry& entry) const
    {
        return entry.formId & (_plugins[entry.plugin].light ? 0xFFFu : 0xFFFFFFu);
    }

    /**
     * The place of the mod of a plugin, by its file name in any case, and its form ID within it, as an action's mod
     * parameter names it. None for a mod the index does not have.
     */
    std::optional<std::size_t> ModIndex::findForm(const std::string_view plugin, const std::uint32_t localId) const
    {
        for (std::size_t place = 0; place < _entries.size(); ++place) {
            const auto& entry = _entries[place];
            if (this->localId(entry) == localId && sameIgnoringCase(_plugins[entry.plugin].name, plugin)) {
                return place;
            }
        }
        return std::nullopt;
    }

    /**
     * The place of a mod by its form ID in this game, as an item's instance names its mods. None for a mod the index does
     * not have.
     */
    std::optional<std::size_t> ModIndex::findFormId(const std::uint32_t formId) const
    {
        const auto found = _formPlace.find(formId);
        return found == _formPlace.end() ? std::nullopt : std::optional{ found->second };
    }

    /**
     * A keyword by its form ID, null for one the scan did not give.
     */
    const ModKeyword* ModIndex::keyword(const std::uint32_t formId) const
    {
        const auto found = _keywordPlace.find(formId);
        return found == _keywordPlace.end() ? nullptr : &_keywords[found->second];
    }

    /**
     * A slot's name as the panel shows it: the name the game gives its attach point, else one made from its editor ID
     * (slotNameOf), else its form ID in hex for a keyword the scan did not give. The game's name is passed over where it
     * is a mod's ("No Muzzle", "No Material").
     */
    std::string ModIndex::slotName(const std::uint32_t attachPoint) const
    {
        const auto* found = keyword(attachPoint);
        if (!found) {
            return std::format("{:08X}", attachPoint);
        }
        const bool usable = !found->name.empty() && !found->name.starts_with("No ");
        return usable ? found->name : slotNameOf(found->editorId);
    }
}
