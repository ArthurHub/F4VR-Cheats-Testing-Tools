#pragma once

#include <memory>

#include "core/game/GameMenusHandler.h"
#include "ui/ToolPanel.h"

#ifdef ENABLE_FALLOUT_VR
namespace f4cf::imgui
{
    class UIImGuiPanel;
}

namespace f4cf::vrui
{
    class UIContainer;
}
#else
// the canvases are held by unique_ptr, which deletes them where the panel is: their whole type is needed
#include "core/imgui/ImGuiCanvas.h"
#endif

namespace cheats_tools
{
    /**
     * The panel in the game: opened only from the mod's quick launch entry in Mods Config, which closes the menu. In VR it
     * is put in front of the player and left there, moved by a hold of the grip, and minimized to the Restore and Exit
     * buttons on the offhand wrist; on flat it is a window on the screen, moved and resized with the mouse, and minimized
     * to a badge at the screen's top right, restored from the quick launch. It hosts the game-free `ui::ToolPanel`, and
     * does what a press asks in the frame update, not where the press is seen. The game side of each runtime is in
     * GamePanelVR.cpp or GamePanelFlat.cpp.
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
            return _open;
        }

        [[nodiscard]] bool isMinimized() const
        {
            return _minimized;
        }

    private:
        void open();
        void setMinimized(bool minimized);

        // the runtime's side: the panel made and dropped, shown or minimized, its look, Back, and what it does each frame
        void createSurface();
        void destroySurface();
        void showMinimized(bool minimized);
        void applyLook();
        bool backPressed() const;
        void updateSurface();

        ui::ToolPanel& _content;
        f4cf::game::GameMenusHandler _gameMenus;
        bool _open = false;
        bool _minimized = false;

#ifdef ENABLE_FALLOUT_VR
        void createWristButtons();

        std::shared_ptr<f4cf::imgui::UIImGuiPanel> _panel;
        std::shared_ptr<f4cf::vrui::UIContainer> _wristButtons;
#else
        bool placePanel(f4cf::imgui::CanvasPlacement& out);
        bool placeBadge(f4cf::imgui::CanvasPlacement& out);

        std::unique_ptr<f4cf::imgui::Canvas> _panel;
        std::unique_ptr<f4cf::imgui::Canvas> _badge;
        // the scale the panel is drawn at, from the screen's height and the text size, which the badge is drawn at too
        float _scale = 1.0f;
#endif

        // what a press asked, done in the frame update: a quick launch press runs in Mods Config's frame, a wrist
        // button's while the UI manager goes over its elements, and the panel's while its frame is built
        bool _openRequested = false;
        bool _closeRequested = false;
        bool _minimizeRequested = false;
        bool _restoreRequested = false;

        std::function<void()> _openListener;
    };
}
