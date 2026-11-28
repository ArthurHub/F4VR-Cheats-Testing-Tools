#include "ItemIndex.h"

#include <algorithm>
#include <numeric>
#include <ranges>
#include <tuple>
#include <utility>

namespace
{
    using namespace cheat_tools_vr::items;

    /**
     * Whether two plugin file names are the same, as Windows compares file names: with no regard to the case of ASCII.
     */
    bool samePlugin(const std::string_view a, const std::string_view b)
    {
        const auto lower = [](const char c) {
            return c >= 'A' && c <= 'Z' ? static_cast<char>(c + 0x20) : c;
        };
        return a.size() == b.size() && std::ranges::equal(a, b, {}, lower, lower);
    }
}

namespace cheat_tools_vr::items
{
    /**
     * Builds the index from the game's scan: the plugins in load order, the groups in the order the Type list shows
     * them under their types, and the items in any order. An item of a plugin the list does not have is left out, and a
     * bit of a group the list does not have is cleared. The sources are All plugins, All ammo, then each plugin with
     * items; the Type list is All, then each type followed by its groups.
     */
    ItemIndex::ItemIndex(std::vector<ItemPlugin> plugins, std::vector<ItemGroupDef> groups, std::vector<ItemEntry> entries)
        : _plugins(std::move(plugins)),
          _groups(std::move(groups))
    {
        if (_groups.size() > MAX_GROUPS) {
            _groups.resize(MAX_GROUPS);
        }
        const std::uint64_t groupBits = _groups.size() == MAX_GROUPS ? ~0ull : (1ull << _groups.size()) - 1;

        std::erase_if(entries, [this](const ItemEntry& entry) {
            return entry.plugin >= _plugins.size();
        });
        std::vector<search::FoldedName> names;
        names.reserve(entries.size());
        for (auto& entry : entries) {
            entry.groups &= groupBits;
            names.emplace_back(entry.name);
        }

        // in name order, as the search folds it; the same name in load order, then by form ID
        std::vector<std::size_t> order(entries.size());
        std::iota(order.begin(), order.end(), std::size_t{ 0 });
        std::ranges::sort(order, [&](const std::size_t a, const std::size_t b) {
            return std::tie(names[a].text(), entries[a].plugin, entries[a].formId) < std::tie(names[b].text(), entries[b].plugin, entries[b].formId);
        });
        _entries.reserve(entries.size());
        _names.reserve(entries.size());
        for (const auto place : order) {
            _entries.push_back(std::move(entries[place]));
            _names.push_back(std::move(names[place]));
        }
        _flyingBricks = std::ranges::any_of(_entries, [](const ItemEntry& entry) {
            return entry.type == ItemType::Ammo && entry.flyingBricks;
        });

        _sources = { { .kind = ItemSource::Kind::AllPlugins }, { .kind = ItemSource::Kind::AllAmmo } };
        std::vector<bool> hasItems(_plugins.size());
        for (const auto& entry : _entries) {
            hasItems[entry.plugin] = true;
        }
        std::vector<std::size_t> pluginSource(_plugins.size());
        for (std::size_t plugin = 0; plugin < _plugins.size(); ++plugin) {
            if (hasItems[plugin]) {
                pluginSource[plugin] = _sources.size();
                _sources.push_back({ .kind = ItemSource::Kind::Plugin, .plugin = plugin });
            }
        }

        _filters = { {} };
        std::array<std::size_t, ITEM_TYPES.size()> typeFilter{};
        std::vector<std::size_t> groupFilter(_groups.size());
        for (const auto type : ITEM_TYPES) {
            typeFilter[static_cast<std::size_t>(type)] = _filters.size();
            _filters.push_back({ .type = type });
            for (std::size_t group = 0; group < _groups.size(); ++group) {
                if (_groups[group].type == type) {
                    groupFilter[group] = _filters.size();
                    _filters.push_back({ .type = type, .group = group });
                }
            }
        }

        // each item adds to the few sources and filters it is in, not to every pair
        _counts.assign(_sources.size() * _filters.size(), 0);
        std::vector<std::size_t> itsFilters;
        for (const auto& entry : _entries) {
            itsFilters = { 0, typeFilter[static_cast<std::size_t>(entry.type)] };
            for (std::size_t group = 0; group < _groups.size(); ++group) {
                if ((entry.groups >> group & 1) != 0 && _groups[group].type == entry.type) {
                    itsFilters.push_back(groupFilter[group]);
                }
            }
            std::array<std::size_t, 3> itsSources{ 0, pluginSource[entry.plugin], 0 };
            std::size_t sourceCount = 2;
            if (entry.type == ItemType::Ammo && (!_flyingBricks || entry.flyingBricks)) {
                itsSources[sourceCount++] = 1;
            }
            for (std::size_t s = 0; s < sourceCount; ++s) {
                for (const auto filter : itsFilters) {
                    ++_counts[itsSources[s] * _filters.size() + filter];
                }
            }
        }
    }

    /**
     * An item's form ID within its plugin: the low 12 bits for a light plugin, else the low 24.
     */
    std::uint32_t ItemIndex::localId(const ItemEntry& entry) const
    {
        return entry.formId & (_plugins[entry.plugin].light ? 0xFFFu : 0xFFFFFFu);
    }

    /**
     * Whether an item is in a source and a filter. All ammo is every ammo, or only Flying BRICKS' rounds while there
     * are any. A source or a filter out of range has nothing.
     */
    bool ItemIndex::isIn(const ItemEntry& entry, const std::size_t source, const std::size_t filter) const
    {
        if (source >= _sources.size() || filter >= _filters.size()) {
            return false;
        }
        const auto& from = _sources[source];
        switch (from.kind) {
        case ItemSource::Kind::AllPlugins:
            break;
        case ItemSource::Kind::AllAmmo:
            if (entry.type != ItemType::Ammo || (_flyingBricks && !entry.flyingBricks)) {
                return false;
            }
            break;
        case ItemSource::Kind::Plugin:
            if (entry.plugin != from.plugin) {
                return false;
            }
            break;
        }
        const auto& by = _filters[filter];
        if (by.type && entry.type != *by.type) {
            return false;
        }
        return !by.group || (entry.groups >> *by.group & 1) != 0;
    }

    /**
     * How many items a source has of a filter, counted when the index was built.
     */
    std::size_t ItemIndex::count(const std::size_t source, const std::size_t filter) const
    {
        if (source >= _sources.size() || filter >= _filters.size()) {
            return 0;
        }
        return _counts[source * _filters.size() + filter];
    }

    /**
     * The places of the items of a source and a filter whose names match a query, in name order: every word of the
     * query starts a word of the name. An empty query matches every item, as the browser with no search shows them all.
     */
    std::vector<std::size_t> ItemIndex::find(const std::size_t source, const std::size_t filter, const search::SearchQuery& query) const
    {
        std::vector<std::size_t> found;
        for (std::size_t place = 0; place < _entries.size(); ++place) {
            if (isIn(_entries[place], source, filter) && (query.empty() || search::matchesName(query, _names[place]))) {
                found.push_back(place);
            }
        }
        return found;
    }

    /**
     * The place of the item of a plugin, by its file name in any case, and its form ID within it, as an action's form
     * parameter names it. None for an item the index does not have.
     */
    std::optional<std::size_t> ItemIndex::findForm(const std::string_view plugin, const std::uint32_t localId) const
    {
        for (std::size_t place = 0; place < _entries.size(); ++place) {
            const auto& entry = _entries[place];
            if (this->localId(entry) == localId && samePlugin(_plugins[entry.plugin].name, plugin)) {
                return place;
            }
        }
        return std::nullopt;
    }

    /**
     * The place of a source by its id: `all`, `ammo`, or a plugin's file name in any case. None for a plugin with no
     * items.
     */
    std::optional<std::size_t> ItemIndex::sourceById(const std::string_view id) const
    {
        for (std::size_t place = 0; place < _sources.size(); ++place) {
            const auto& source = _sources[place];
            if ((source.kind == ItemSource::Kind::AllPlugins && id == "all") || (source.kind == ItemSource::Kind::AllAmmo && id == "ammo") ||
                (source.kind == ItemSource::Kind::Plugin && samePlugin(_plugins[source.plugin].name, id))) {
                return place;
            }
        }
        return std::nullopt;
    }

    /**
     * A filter's id: `all`, a type's (`weapons`), or a group's (`weapons.energy`).
     */
    std::string ItemIndex::filterId(const std::size_t filter) const
    {
        if (filter >= _filters.size() || !_filters[filter].type) {
            return "all";
        }
        const auto& by = _filters[filter];
        return by.group ? _groups[*by.group].id : std::string(itemTypeId(*by.type));
    }

    /**
     * The place of a filter by its id, as filterId gives it. None for an id the Type list does not have.
     */
    std::optional<std::size_t> ItemIndex::filterById(const std::string_view id) const
    {
        for (std::size_t place = 0; place < _filters.size(); ++place) {
            if (filterId(place) == id) {
                return place;
            }
        }
        return std::nullopt;
    }
}
