#pragma once

#include <memory>

#include "core/game/GameMenusHandler.h"
#include "ui/ToolPanel.h"

namespace f4cf::imgui
{
    class UIImGuiPanel;
}

namespace f4cf::vrui
{
    class UIContainer;
}

namespace cheats_tools
{
    /**
     * The panel in the world: opened only from the mod's quick launch entry in Mods Config FO4 VR, which closes the menu,
     * put in front of the player and left there, moved by a hold of the grip, and minimized to the Restore and Exit
     * buttons on the offhand wrist. It hosts the game-free `ui::ToolPanel`, and does what a press asks in the frame
     * update, not where the press is seen.
     */
    class GamePanel
    {
    public:
        explicit GamePanel(ui::ToolPanel& content);

        void registerQuickLaunch();
        void onGameLoaded();
        void onFrameUpdate();
        bool show();
        void close();
        void minimizeForMove();

        // told each time the panel opens, on the game thread
        void setOpenListener(std::function<void()> listener)
        {
            _openListener = std::move(listener);
        }

        [[nodiscard]] bool isOpen() const
        {
            return _panel != nullptr;
        }

        [[nodiscard]] bool isMinimized() const
        {
            return _minimized;
        }

    private:
        void open();
        void setMinimized(bool minimized);
        void applyLook();
        void createWristButtons();
        bool backPressed() const;

        ui::ToolPanel& _content;
        std::shared_ptr<f4cf::imgui::UIImGuiPanel> _panel;
        std::shared_ptr<f4cf::vrui::UIContainer> _wristButtons;
        f4cf::game::GameMenusHandler _gameMenus;
        bool _minimized = false;

        // what a press asked, done in the frame update: a quick launch press runs in Mods Config's frame, a wrist
        // button's while the UI manager goes over its elements, and the panel's while its frame is built
        bool _openRequested = false;
        bool _closeRequested = false;
        bool _minimizeRequested = false;
        bool _restoreRequested = false;

        std::function<void()> _openListener;
    };
}
