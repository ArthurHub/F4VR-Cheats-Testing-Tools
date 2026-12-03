#include "DevBenchTool.h"

#include <algorithm>
#include <format>
#include <stdexcept>

#include "ActionJson.h"
#include "devbench/DevBench.h"
#include "strings/Strings.h"
#include "ui/Pages.h"

using cheats_tools::strings::g_strings;
using json = nlohmann::json;

namespace
{
    constexpr auto FRONT_PAGE = "front";

    // the most items one items call lists
    constexpr std::int64_t MAX_ITEMS = 500;

    /**
     * A text argument by name, its default where it is not given; another type throws.
     */
    std::string textArg(const json& args, const char* name, const char* fallback)
    {
        if (!args.contains(name)) {
            return fallback;
        }
        if (!args[name].is_string()) {
            throw std::invalid_argument(std::format("{} must be a text", name));
        }
        return args[name].get<std::string>();
    }
}

namespace cheats_tools::tool
{
    /**
     * Adds the mod's actions, description and state to its devbench tool, at load, before the tool registers as the
     * game loads. Each action runs on the game thread, the default.
     */
    void DevBenchTool::registerTool()
    {
        // an agent picks the mod's tool by this line: name what it does as features land
        devbench::setToolDescription(
            "CheatsToolsFO4VR (Cheats and Tools FO4 VR): a panel in the world of cheats and test tools for the running game. Every operation "
            "is an action run by id (actions, run, reset), and the panel is driven by panel (open, close, page, search) and pressed "
            "through its targets. items finds the load order's items, to add one with run items.add; inventory lists the player's stacks and what "
            "Remove every item keeps; player reads every player cheat and value; perks lists the perk chart, a rank set with run player.perkRank; "
            "markers lists the map markers by worldspace, gone to with run navigation.goMarker; position reads where the player is; npcs finds "
            "the load order's NPCs, spawned with run actors.spawn; spawned lists the spawns of this session, one removed with run actors.removeSpawn, all with run "
            "actors.removeSpawned; world reads the date, time and timescale, set with run world.hour, world.day, world.month, world.year and "
            "world.timescale, the time of day frozen with run world.freezeTime, and the difficulty with run world.difficulty, world.damageTaken "
            "and world.damageDealt; weathers lists the load order's weathers, set with run world.setWeather");
        devbench::addAction({ .name = "actions",
            .description = "every action: id, class (readOnly, temporary, persistent, destructive), params (name, type, default where optional), "
                           "its name in the panel, the page its row is on, on and override for a temporary one (onName: the front page's name for it while on), and value for a "
                           "value action (value, min and max of its row, "
                           "detail: what the help line adds; null with no game)",
            .handler = [this](const json&) {
                return listActions();
            } });
        devbench::addAction({ .name = "run",
            .description = "run an action by id with its params, as its row does, and answer its result: status (done, failed, refused, pending), message "
                           "(what the help line tells), data. A refusal (an unknown id, a missing or wrong param) is a result, not an error. A destructive "
                           "action runs only with confirm: true; saveFirst: true saves first (session.save) and answers pending with data save, the save's "
                           "name: the action runs once the game says the save is done, and state's lastResult tells its result, pending null then",
            .arguments = { { "id", { { "type", "string" }, { "description", "run: the action's id, as actions lists it (developer.whereAmI)" } } },
                { "params",
                    { { "type", "object" },
                        { "description",
                            "run: the action's params by name, as actions lists them; one with a default may be left out. A form is "
                            "{\"plugin\": \"Fallout4.esm\", \"localId\": \"0x800\"}" } } } },
            .handler = [this](const json& args) {
                return run(args);
            } });
        devbench::addAction({ .name = "reset",
            .description = "Reset all: turn off every temporary action that is on, and answer the result, its data each id and "
                           "whether it was turned off",
            .handler = [this](const json&) {
                return reset();
            } });
        devbench::addAction({ .name = "panel",
            .description = "the panel in the world: open or close it, show a page, search the area list, and answer open, minimized, page and search. "
                           "Targets to press: area (by its id), page (<area>.<page>), row (by its action's id, and frontPage.spawn.<n> for "
                           "a spawn's Remove), button (a "
                           "dialog's by its label: a destructive row opens the confirmation, whose buttons are its verb, Save first and Cancel)",
            .arguments = { { "open",
                               { { "type", "boolean" },
                                   { "description", "panel: true opens the panel on the front page (shows it again while minimized), false closes it; done first" } } },
                { "page",
                    { { "type", "string" },
                        { "description", "panel: the page to show: <area>.<page> (developer.session), an area's id for its first page, or front; needs the panel open" } } },
                { "search", { { "type", "string" }, { "description", "panel: the area list's search query, empty to clear it; needs the panel open" } } } },
            .handler = [this](const json& args) {
                return panel(args);
            } });
        devbench::addAction({ .name = "console",
            .description = "what the game console printed, from when the capture started (the first call starts it, with what the console's buffer still "
                           "held): lines, each its number n and text, after since, and last, the latest line's number to pass as since next time",
            .arguments = { { "since",
                { { "type", "integer" }, { "description", "console: the lines after this line number, as last answered; 0 or none for every line kept" } } } },
            .handler = [this](const json& args) {
                return console(args);
            } });
        devbench::addAction({ .name = "inventory",
            .description = "every stack of the player's inventory, in its order: name, plugin and localId (the form items.add takes), type (the record's), "
                           "count, worn, and keep: why Remove every item (items.removeAll) keeps it (pipBoy, quest, notPlayable, holotape, powerArmor), null where it "
                           "removes it; with the stacks and items it would remove and keep",
            .handler = [this](const json&) {
                return inventory();
            } });
        devbench::addAction({ .name = "player",
            .description = "every player cheat and value at once, as the game has them: cheats (each on or off), health, ap and rads (current, max, "
                           "base), carryWeight (total, bonus, baseSetting), speedMult and animationMult, jumpHeight and fallHeight (their game settings), "
                           "special (each stat), level, xp, perkPoints, survival, and heldSettings (each setting the mod "
                           "holds and its value from before)",
            .handler = [this](const json&) {
                return _player ? _player() : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "perks",
            .description = "the perk chart of the load order (read on the first call), in its order: Strength to Luck, then other. Answers total (how "
                           "many match), chart (how many perks it has) and perks, each its name, plugin and localId (the form player.perkRank takes), "
                           "special (its section), needs (the SPECIAL value its first rank needs), levels (each rank's), ranks, rank (the player's), and text (the game's text of "
                           "the next rank, the last at the top)",
            .arguments = { { "special", { { "type", "string" }, { "description", "perks: one section, a SPECIAL stat (strength ... luck) or other; none for every one" } } },
                { "query", { { "type", "string" }, { "description", "perks: words that each start a word of the name; none lists every perk" } } },
                { "records",
                    { { "type", "boolean" },
                        { "description",
                            "perks: true lists the perk records the chart is built from instead, every one, with formId, playable, hidden, level, next, special "
                            "and needs, to check a perk the chart leaves out" } } },
                { "limit", { { "type", "integer" }, { "description", "perks: the most to list, 50 by default, up to 500" } } } },
            .handler = [this](const json& args) {
                return _perks ? _perks(args) : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "favorites",
            .description = "the favorites of Favorites.toml, in the file's order: each its favorite (its place from 1, which favorites.remove takes), action, "
                           "params (as run gets them), name, kept (local time), and canRun with why where it cannot (the plugin not loaded, the record "
                           "or bookmark gone); error where the file is not TOML, skipped for entries left out. Keep one with run favorites.add: action, "
                           "params as a TOML inline table, as the file has them ({ count = 25, item = { plugin = \"Fallout4.esm\", form = 0x023736 } }), "
                           "and optionally name",
            .handler = [this](const json&) {
                return listFavorites();
            } });
        devbench::addAction({ .name = "markers",
            .description = "the load order's map markers (read on the first call), by worldspace in load order, then by name: those of a worldspace whose "
                           "names match a query. Answers total (how many match), unnamed (how many have no name and are left out), worldspaces (each "
                           "its id, name and count) and markers, each its name, plugin and localId (the form navigation.goMarker takes), worldspace "
                           "(its id), position, heading (degrees), shown, fastTravel and hidden (its flags now), raw (the bytes at 0x10 to 0x13 of its "
                           "map marker data) and disabled (its reference)",
            .arguments = { { "worldspace",
                               { { "type", "string" }, { "description", "markers: all (the default), or a worldspace's id as worldspaces lists it (Fallout4.esm:0x3C)" } } },
                { "query", { { "type", "string" }, { "description", "markers: words that each start a word of the name; none lists every marker" } } },
                { "limit", { { "type", "integer" }, { "description", "markers: the most to list, 50 by default, up to 1000" } } } },
            .handler = [this](const json& args) {
                return _navigation.markers ? _navigation.markers(args) : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "position",
            .description = "where the player is: cell (name, formId, plugin, localId), interior, worldspace (the same, for an exterior), location "
                           "(its name), position, heading (degrees, 0 north), furniture (the reference the player sits in, null for none), "
                           "goBlocked (why Go refuses now, empty where it moves) and queuedMove (a move the game has yet to make)",
            .handler = [this](const json&) {
                return _navigation.position ? _navigation.position() : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "npcs",
            .description =
                "the load order's NPC records (read on the first call), every one, in name order: those of a source and a type whose names "
                "match a query. Answers records, names (how many names they have), sharedName (how many records share a name with "
                "another), total (how many match) and npcs, each its name, plugin and localId (the form actors.spawn takes), formId, type "
                "(humans, ghouls, superMutants, synths, robots, creatures, other), unique, leveled, preset (flagged a face preset), sameName (how many records have its name) "
                "and race",
            .arguments = { { "query", { { "type", "string" }, { "description", "npcs: words that each start a word of the name; none lists every NPC" } } },
                { "source", { { "type", "string" }, { "description", "npcs: all (the default), or a plugin's file name" } } },
                { "type", { { "type", "string" }, { "description", "npcs: all (the default), or a type: humans, ghouls, superMutants, synths, robots, creatures, other" } } },
                { "limit", { { "type", "integer" }, { "description", "npcs: the most to list, 50 by default, up to 1000" } } },
                { "keywords", { { "type", "boolean" }, { "description", "npcs: true adds each race's keywords' editor IDs (raceKeywords)" } } },
                { "form",
                    { { "type", "string" },
                        { "description",
                            "npcs: a record's form ID in hex (00002F1E) instead: that record as the game has it, listed or not: name and storedName, flags, "
                            "templateUseFlags, template and its type, preset, unique, leveled, race" } } } },
            .handler = [this](const json& args) {
                return _actors.npcs ? _actors.npcs(args) : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "spawned",
            .description = "the spawns of this session, the front page's list, in order: each its spawn (the number actors.removeSpawn takes), "
                           "npc, plugin and localId, count (asked), left (still there), as, when and where, and actors, each its reference and as the "
                           "game has it now: disabled, deleted, lifeState (0 alive), distance and position, aggression, inCombat, hostileToPlayer, "
                           "hasHighProcess, factions (each faction its record gives it, PlayerFaction and RaiderFaction, with its rank, negative for not "
                           "a member); gone for one no longer there. actors: how many are left in all; pendingFoes: foes waiting for their AI to attack",
            .handler = [this](const json&) {
                return _actors.spawned ? _actors.spawned() : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "world",
            .description = "the game's calendar at once: hour (0 to 24), clock, day, month (1 to 12), year (2287), date, daysPassed (the days the "
                           "game's timers count), timescale, frozen (the hour and daysPassed Freeze the time of day holds, null while off), and "
                           "difficulty: level (0 Very Easy to 4 Very Hard, 5 Survival, 6 True Survival), name, survival, damageTaken and "
                           "damageDealt (multipliers, times the difficulty's own) and settings (each damage setting now and the game's)",
            .handler = [this](const json&) {
                return _world.world ? _world.world() : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "weathers",
            .description = "the load order's weathers, set with run world.setWeather and held with run world.holdWeather: total and weathers, "
                           "each its name (editor ID), formId, plugin and localId (the form world.setWeather takes), kind (its section of World » Weather: "
                           "clear, rain, fog, storm, cloudy, other), data (its raw data bytes, the classification "
                           "flags in byte 11: 1 pleasant, 2 cloudy, 4 rainy, 8 snow), fog (its raw fog data: the distances, day and night), "
                           "precipitation and spells (whether it has them); sky: the current, last, default and override weathers, currentPct "
                           "(how far the current one has blended in, 0 to 1) and flags; held: the weather the mod holds, null for none; kinds: how many "
                           "weathers each kind has",
            .arguments = { { "query", { { "type", "string" }, { "description", "weathers: a part of the editor ID, case as written; none lists every weather" } } } },
            .handler = [this](const json& args) {
                return _world.weathers ? _world.weathers(args) : json{ { "loaded", false } };
            } });
        devbench::addAction({ .name = "items",
            .description = "the load order's items, as the item browser lists them (read on the first call): those of a source and a type whose names "
                           "match a query, in name order. Answers total (how many match) and items, each its name, plugin and localId (the form "
                           "items.add takes), type, groups, and have (how many the player has)",
            .arguments = { { "query", { { "type", "string" }, { "description", "items: words that each start a word of the name; none lists every item" } } },
                { "source", { { "type", "string" }, { "description", "items: all (the default), or a plugin's file name" } } },
                { "type",
                    { { "type", "string" },
                        { "description", "items: all (the default), a type (weapons, armor, ammo, aid, books, misc, keys) or a group (weapons.energy, aid.chems, ...)" } } },
                { "limit", { { "type", "integer" }, { "description", "items: the most to list, 50 by default, up to 500" } } },
                { "keywords", { { "type", "boolean" }, { "description", "items: true adds each item's keywords' editor IDs" } } },
                { "slots", { { "type", "boolean" }, { "description", "items: true adds each armor's biped slots (30 to 61) and race (its name and form ID)" } } } },
            .handler = [this](const json& args) {
                return items(args);
            } });
        devbench::setStateProvider<ToolState>(
            "panel: open, minimized, page (<area>.<page> or front), query; on: the ids of the temporary actions that are on; lastResult: the name, "
            "status and message of the result the help line tells last, null before any; lastAction: the front page's last action, which "
            "session.rerun runs again (action, params, name: what its describe names, empty for the action's own, result), null before any; pending: the run waiting for a save "
            "(action, save, waitedMs), "
            "null when none; confirmation: the destructive action the panel's confirmation asks about (action, saveBlocked: Save first is "
            "disabled), null while none is open; console: capturing, lastLine (the latest line's number), "
            "selected (the console's selected reference, empty for none)",
            [this](ToolState& state) {
                captureState(state);
            },
            &DevBenchTool::stateToJson);
    }

    /**
     * Every action of the registry, in the order registered, with its name in the panel, the page its row is on where the
     * panel has one, and whether a temporary one is on now, is an override, and what the front page names it while on.
     */
    json DevBenchTool::listActions() const
    {
        auto list = json::array();
        for (const auto action : _registry.actions()) {
            auto entry = toJson(*action);
            entry["name"] = g_strings.get(ui::actionKey(action->id));
            for (const auto& area : _panel.areas()) {
                for (const auto& page : area.pages) {
                    if (std::ranges::any_of(page.rows, [&](const ui::PageRow& row) {
                            return row.actionId == action->id;
                        })) {
                        entry["page"] = area.id + "." + page.id;
                    }
                }
            }
            if (action->actionClass == actions::ActionClass::Temporary) {
                const bool on = action->isOn();
                entry["on"] = on;
                entry["override"] = action->isOverride;
                if (on && action->onName) {
                    entry["onName"] = action->onName();
                }
            }
            list.push_back(std::move(entry));
        }
        return { { "actions", std::move(list) } };
    }

    /**
     * The favorites as the file has them now, each with whether it can run and why not, as the Favorites page shows them.
     */
    json DevBenchTool::listFavorites() const
    {
        if (!_favorites) {
            return { { "loaded", false } };
        }
        const auto read = _favorites();
        auto list = json::array();
        for (std::size_t i = 0; i < read.favorites.size(); ++i) {
            const auto& favorite = read.favorites[i];
            auto params = json::object();
            for (const auto& [name, value] : favorite.params) {
                params[name] = toJson(value);
            }
            const auto why = _registry.whyNot(favorite.action, favorite.params);
            list.push_back({ { "favorite", i + 1 },
                { "action", favorite.action },
                { "params", std::move(params) },
                { "name", favorite.name },
                { "kept", favorite.kept },
                { "canRun", why.empty() },
                { "why", why.empty() ? json() : json(why) } });
        }
        json result{ { "favorites", std::move(list) }, { "skipped", read.skipped } };
        if (!read.error.empty()) {
            result["error"] = read.error;
        }
        return result;
    }

    /**
     * Runs an action by id with its parameters through the registry, as a row does, and shows the result in the panel.
     * Parameters that are no values throw; one the action refuses is a result.
     */
    json DevBenchTool::run(const json& args)
    {
        if (!args.contains("id") || !args["id"].is_string()) {
            throw std::invalid_argument("run needs id, the action's id as actions lists it");
        }
        const auto id = args["id"].get<std::string>();
        const auto params = paramsFromJson(args.value("params", json()));
        auto result = _registry.run(id, params);
        auto answer = toJson(result);
        answer["id"] = id;
        _panel.showResult(id, std::move(result));
        return answer;
    }

    /**
     * The front page's Reset all.
     */
    json DevBenchTool::reset()
    {
        return toJson(_panel.resetAll());
    }

    /**
     * Opens or closes the panel, then shows a page and a search, in that order, and answers the panel as it is then. A
     * page or a search while the panel is closed throws, as does a page it does not have.
     */
    json DevBenchTool::panel(const json& args)
    {
        if (args.contains("open")) {
            if (!args["open"].is_boolean()) {
                throw std::invalid_argument("open must be true or false");
            }
            if (args["open"].get<bool>()) {
                if (!_host.show()) {
                    throw std::runtime_error("not opened: load a game first, as the panel acts on the running game");
                }
            } else {
                _host.close();
            }
        }
        const bool page = args.contains("page");
        const bool search = args.contains("search");
        if ((page || search) && !_host.isOpen()) {
            throw std::runtime_error("the panel is closed: open it with open: true");
        }
        if (page) {
            if (!args["page"].is_string()) {
                throw std::invalid_argument("page must be a text: <area>.<page>, an area's id, or front");
            }
            showPage(args["page"].get<std::string>());
        }
        if (search) {
            if (!args["search"].is_string()) {
                throw std::invalid_argument("search must be a text");
            }
            _panel.setSearchQuery(args["search"].get<std::string>());
        }
        return panelJson();
    }

    /**
     * The lines the game console printed after a number, starting the capture on the first call. Answers whether it
     * captures, the lines, and the latest line's number for the next call.
     */
    json DevBenchTool::console(const json& args)
    {
        const auto& since = args.contains("since") ? args["since"] : json();
        if (!since.is_null() && !since.is_number_unsigned() && !(since.is_number_integer() && since.get<std::int64_t>() >= 0)) {
            throw std::invalid_argument("since must be a line number, 0 or more");
        }
        const bool capturing = _console.startCapture();
        auto lines = json::array();
        for (const auto& line : _console.lines->since(since.is_null() ? 0 : since.get<std::uint64_t>())) {
            lines.push_back({ { "n", line.number }, { "text", line.text } });
        }
        return { { "capturing", capturing }, { "lines", std::move(lines) }, { "last", _console.lines->lastNumber() } };
    }

    /**
     * Every stack of the player's inventory with why Remove every item keeps it, and what it would remove and keep, so
     * the keep rule is checked in the game before anything is removed.
     */
    json DevBenchTool::inventory() const
    {
        auto list = json::array();
        std::uint32_t removeStacks = 0;
        std::uint32_t removeItems = 0;
        std::uint32_t keepStacks = 0;
        std::uint32_t keepItems = 0;
        for (const auto& stack : _items.inventory()) {
            const bool kept = stack.keep != items::KeepReason::None;
            (kept ? keepStacks : removeStacks) += 1;
            (kept ? keepItems : removeItems) += stack.count;
            list.push_back({ { "name", stack.name },
                { "plugin", stack.plugin },
                { "localId", std::format("0x{:X}", stack.localId) },
                { "type", stack.type },
                { "count", stack.count },
                { "worn", stack.worn },
                { "keep", kept ? json(items::keepReasonId(stack.keep)) : json(nullptr) } });
        }
        return { { "stacks", std::move(list) },
            { "remove", { { "stacks", removeStacks }, { "items", removeItems } } },
            { "keep", { { "stacks", keepStacks }, { "items", keepItems } } } };
    }

    /**
     * The items of a source and a type whose names match a query, in name order, up to a limit. A source or a type the
     * index does not have throws, and so do items asked for before the game's data is loaded.
     */
    json DevBenchTool::items(const json& args) const
    {
        const auto index = _items.index();
        if (!index) {
            throw std::runtime_error("the items are not read: load a game first");
        }
        const auto sourceId = textArg(args, "source", "all");
        const auto source = index->sourceById(sourceId);
        if (!source) {
            throw std::invalid_argument(std::format("no source {}: all, or the file name of a plugin with items", sourceId));
        }
        const auto typeId = textArg(args, "type", "all");
        const auto filter = index->filterById(typeId);
        if (!filter) {
            std::string known;
            for (std::size_t place = 0; place < index->filters().size(); ++place) {
                known += (place ? ", " : "") + index->filterId(place);
            }
            throw std::invalid_argument(std::format("no type {}: {}", typeId, known));
        }
        if (args.contains("limit") && !args["limit"].is_number_integer()) {
            throw std::invalid_argument("limit must be a whole number");
        }
        const auto limit = args.contains("limit") ? args["limit"].get<std::int64_t>() : 50;
        if (limit < 1 || limit > MAX_ITEMS) {
            throw std::invalid_argument(std::format("limit must be 1 to {}", MAX_ITEMS));
        }
        const bool withKeywords = args.contains("keywords") && args["keywords"].is_boolean() && args["keywords"].get<bool>();
        const bool withSlots = args.contains("slots") && args["slots"].is_boolean() && args["slots"].get<bool>();

        const auto found = index->find(*source, *filter, search::SearchQuery(textArg(args, "query", "")));
        auto list = json::array();
        for (std::size_t i = 0; i < found.size() && std::cmp_less(i, limit); ++i) {
            const auto& entry = index->entries()[found[i]];
            auto groups = json::array();
            for (std::size_t group = 0; group < index->groups().size(); ++group) {
                if ((entry.groups >> group & 1) != 0) {
                    groups.push_back(index->groups()[group].id);
                }
            }
            json item{ { "name", index->name(found[i]) },
                { "plugin", index->plugins()[entry.plugin].name },
                { "localId", std::format("0x{:X}", index->localId(entry)) },
                { "type", items::itemTypeId(entry.type) },
                { "groups", std::move(groups) },
                { "have", _items.inventoryCount(entry.formId) } };
            if (withKeywords) {
                item["keywords"] = _items.keywords(entry.formId);
            }
            if (withSlots && entry.type == items::ItemType::Armor && _items.armor) {
                const auto armor = _items.armor(entry.formId);
                item["slots"] = armor.slots;
                item["race"] = armor.race;
            }
            list.push_back(std::move(item));
        }
        return { { "total", found.size() }, { "items", std::move(list) } };
    }

    /**
     * The page the panel shows, `<area>.<page>`, or front.
     */
    std::string DevBenchTool::shownPage() const
    {
        const auto& selection = _panel.selection();
        const auto& areas = _panel.areas();
        if (selection.isFrontPage() || *selection.area >= areas.size() || selection.page >= areas[*selection.area].pages.size()) {
            return FRONT_PAGE;
        }
        const auto& area = areas[*selection.area];
        return area.id + "." + area.pages[selection.page].id;
    }

    /**
     * Shows a page by `<area>.<page>`, an area's first page by its id, or the front page. One the panel does not have
     * throws, with the pages it has.
     */
    void DevBenchTool::showPage(const std::string& page)
    {
        if (page == FRONT_PAGE) {
            _panel.openFrontPage();
            return;
        }
        const auto dot = page.find('.');
        const auto areaId = page.substr(0, dot);
        const auto pageId = dot == std::string::npos ? std::string() : page.substr(dot + 1);
        const auto& areas = _panel.areas();
        std::string known = FRONT_PAGE;
        for (std::size_t a = 0; a < areas.size(); ++a) {
            for (std::size_t p = 0; p < areas[a].pages.size(); ++p) {
                if (areas[a].id == areaId && (pageId.empty() ? p == 0 : areas[a].pages[p].id == pageId)) {
                    _panel.openPage(a, p);
                    return;
                }
                known += ", " + areas[a].id + "." + areas[a].pages[p].id;
            }
        }
        throw std::invalid_argument(std::format("the panel has no page {}: it has {}", page, known));
    }

    /**
     * The panel as the panel action answers it.
     */
    json DevBenchTool::panelJson() const
    {
        return { { "open", _host.isOpen() }, { "minimized", _host.isMinimized() }, { "page", shownPage() }, { "search", _panel.searchQuery() } };
    }

    /**
     * Game thread, each frame while the tool is armed: the panel, what is on, the last result and the console, as plain
     * values.
     */
    void DevBenchTool::captureState(ToolState& state) const
    {
        state.open = _host.isOpen();
        state.minimized = _host.isMinimized();
        state.page = shownPage();
        state.query = _panel.searchQuery();
        for (const auto action : _tracker.onActions()) {
            state.on.push_back(action->id);
        }
        if (const auto& last = _panel.lastResult()) {
            state.lastName = last->name;
            state.lastStatus = statusName(last->result.status);
            state.lastMessage = last->result.message;
        }
        if (const auto& action = _tracker.lastAction()) {
            json params = json::object();
            for (const auto& [name, value] : action->params) {
                params[name] = toJson(value);
            }
            state.lastAction = { { "action", action->action }, { "params", std::move(params) }, { "name", action->name }, { "result", toJson(action->result) } };
        }
        if (const auto pending = _registry.pending()) {
            state.pendingAction = pending->actionId;
            state.pendingSave = pending->save;
            state.pendingMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - pending->since).count();
        }
        if (const auto& confirmation = _panel.confirmation()) {
            state.confirmAction = confirmation->actionId;
            state.confirmSaveBlocked = _panel.saveBlocked();
        }
        state.consoleCapturing = _console.isCapturing();
        state.consoleLastLine = _console.lines->lastNumber();
        state.selectedReference = _console.selectedReference();
    }

    /**
     * Devbench's thread: the state's JSON, from its captured values only.
     */
    json DevBenchTool::stateToJson(const ToolState& state)
    {
        json last = nullptr;
        if (state.lastName) {
            last = { { "name", *state.lastName }, { "status", state.lastStatus }, { "message", state.lastMessage } };
        }
        json pending = nullptr;
        if (state.pendingAction) {
            pending = { { "action", *state.pendingAction }, { "save", state.pendingSave }, { "waitedMs", state.pendingMs } };
        }
        json confirmation = nullptr;
        if (state.confirmAction) {
            confirmation = { { "action", *state.confirmAction }, { "saveBlocked", state.confirmSaveBlocked } };
        }
        return { { "panel", { { "open", state.open }, { "minimized", state.minimized }, { "page", state.page }, { "query", state.query } } },
            { "on", state.on },
            { "lastResult", std::move(last) },
            { "lastAction", state.lastAction },
            { "pending", std::move(pending) },
            { "confirmation", std::move(confirmation) },
            { "console", { { "capturing", state.consoleCapturing }, { "lastLine", state.consoleLastLine }, { "selected", state.selectedReference } } } };
    }
}
