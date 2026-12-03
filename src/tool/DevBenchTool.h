#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"
#include "f4vr/ConsoleLines.h"
#include "favorites/Favorites.h"
#include "items/ItemIndex.h"
#include "items/KeepRule.h"
#include "ui/ToolPanel.h"

namespace cheats_tools::tool
{
    /**
     * What the tool asks of the panel's host in the world, which the tests give without a game.
     */
    struct PanelHost
    {
        std::function<bool()> isOpen;
        std::function<bool()> isMinimized;
        // opens it, or shows it again while minimized; false while no game is loaded
        std::function<bool()> show;
        std::function<void()> close;
    };

    /**
     * What the tool asks of the game console, which the tests give without a game.
     */
    struct ConsoleHost
    {
        // starts copying the console's output, once; false where it could not
        std::function<bool()> startCapture;
        std::function<bool()> isCapturing;
        // the console's selected reference as shown, empty for none
        std::function<std::string()> selectedReference;
        const f4cf::f4vr::ConsoleLines* lines = nullptr;
    };

    /**
     * An armor's biped slots (30 to 61) and the race it is made for, its name and form ID; empty for other items.
     */
    struct ArmorFacts
    {
        std::vector<int> slots;
        std::string race;
    };

    /**
     * What the tool asks of the game's items, which the tests give without a game.
     */
    struct ItemsHost
    {
        // the items of the load order, read on the first call; null before the game's data is loaded
        std::function<const items::ItemIndex*()> index;
        // how many of an item, by its form ID, the player has
        std::function<int(std::uint32_t)> inventoryCount;
        // the editor IDs of an item's keywords, by its form ID
        std::function<std::vector<std::string>(std::uint32_t)> keywords;
        // an armor's biped slots and race, by its form ID
        std::function<ArmorFacts(std::uint32_t)> armor;
        // every stack of the player's inventory, with why Remove every item keeps it
        std::function<std::vector<items::ListedStack>()> inventory;
    };

    /**
     * What the tool asks of the game's places, which the tests give without a game.
     */
    struct NavigationHost
    {
        // the map markers of a worldspace and a query, as `markers` answers them, for its arguments
        std::function<nlohmann::json(const nlohmann::json&)> markers;
        // where the player is, as `position` answers it
        std::function<nlohmann::json()> position;
    };

    /**
     * What the tool asks of the game's actors, which the tests give without a game.
     */
    struct ActorsHost
    {
        // the NPC records of a query, a source and a type, as `npcs` answers them, for its arguments
        std::function<nlohmann::json(const nlohmann::json&)> npcs;
        // the actors spawned this session, as `spawned` answers them
        std::function<nlohmann::json()> spawned;
    };

    /**
     * What the World area reads for the tool.
     */
    struct WorldHost
    {
        // the date, time, timescale, freeze and difficulty at once, as `world` answers them
        std::function<nlohmann::json()> world;
        // the load order's weathers and the sky's, as `weathers` answers them, for its arguments
        std::function<nlohmann::json(const nlohmann::json&)> weathers;
    };

    /**
     * The mod's state as the tool's `state` answers it, captured each frame: plain values only.
     */
    struct ToolState
    {
        bool open = false;
        bool minimized = false;
        std::string page;
        std::string query;
        std::vector<std::string> on;
        std::optional<std::string> lastName;
        std::string lastStatus;
        std::string lastMessage;
        // the front page's last action, as JSON, null before any
        nlohmann::json lastAction;
        std::optional<std::string> pendingAction;
        std::string pendingSave;
        std::int64_t pendingMs = 0;
        std::optional<std::string> confirmAction;
        bool confirmSaveBlocked = false;
        bool consoleCapturing = false;
        std::uint64_t consoleLastLine = 0;
        std::string selectedReference;
    };

    /**
     * The mod's devbench actions: `actions` lists the registry's actions, `run` runs one by id with its parameters,
     * `reset` is the front page's Reset all, and `panel` opens and closes the panel and shows a page or a search. Each
     * runs on the game thread, where devbench queues it to the next frame, and goes through the registry, the tracker
     * and the panel as a press does, so the panel's help line tells its result too. `console` reads what the game
     * console printed.
     */
    class DevBenchTool
    {
    public:
        DevBenchTool(actions::ActionRegistry& registry, actions::SessionTracker& tracker, ui::ToolPanel& panel)
            : _registry(registry),
              _tracker(tracker),
              _panel(panel)
        {}

        void setHost(PanelHost host)
        {
            _host = std::move(host);
        }

        void setConsole(ConsoleHost console)
        {
            _console = std::move(console);
        }

        void setItems(ItemsHost items)
        {
            _items = std::move(items);
        }

        // every player cheat and value at once, as `player` answers them
        void setPlayer(std::function<nlohmann::json()> read)
        {
            _player = std::move(read);
        }

        // the perk chart's perks, as `perks` answers them, for its arguments
        void setPerks(std::function<nlohmann::json(const nlohmann::json&)> read)
        {
            _perks = std::move(read);
        }

        void setNavigation(NavigationHost navigation)
        {
            _navigation = std::move(navigation);
        }

        void setActors(ActorsHost actors)
        {
            _actors = std::move(actors);
        }

        void setWorld(WorldHost world)
        {
            _world = std::move(world);
        }

        // the favorites as the file has them now, as `favorites` lists them
        void setFavorites(std::function<favorites::FavoritesRead()> read)
        {
            _favorites = std::move(read);
        }

        void registerTool();

        nlohmann::json listActions() const;
        nlohmann::json run(const nlohmann::json& args);
        nlohmann::json reset();
        nlohmann::json panel(const nlohmann::json& args);
        nlohmann::json console(const nlohmann::json& args);
        nlohmann::json items(const nlohmann::json& args) const;
        nlohmann::json inventory() const;
        nlohmann::json listFavorites() const;

        void captureState(ToolState& state) const;
        static nlohmann::json stateToJson(const ToolState& state);

    private:
        std::string shownPage() const;
        void showPage(const std::string& page);
        nlohmann::json panelJson() const;

        actions::ActionRegistry& _registry;
        actions::SessionTracker& _tracker;
        ui::ToolPanel& _panel;
        PanelHost _host;
        ConsoleHost _console;
        ItemsHost _items;
        std::function<nlohmann::json()> _player;
        std::function<nlohmann::json(const nlohmann::json&)> _perks;
        NavigationHost _navigation;
        ActorsHost _actors;
        WorldHost _world;
        std::function<favorites::FavoritesRead()> _favorites;
    };
}
