#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"
#include "ui/ToolPanel.h"

namespace cheat_tools_vr::tool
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
    };

    /**
     * The mod's devbench actions: `actions` lists the registry's actions, `run` runs one by id with its parameters,
     * `reset` is the front page's Reset all, and `panel` opens and closes the panel and shows a page or a search. Each
     * runs on the game thread, where devbench queues it to the next frame, and goes through the registry, the tracker
     * and the panel as a press does, so the panel's help line tells its result too.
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

        void registerTool();

        nlohmann::json listActions() const;
        nlohmann::json run(const nlohmann::json& args);
        nlohmann::json reset();
        nlohmann::json panel(const nlohmann::json& args);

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
    };
}
