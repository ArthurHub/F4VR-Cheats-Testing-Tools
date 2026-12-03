#include "GamePanel.h"

#include "Config.h"
#include "core/common/MatrixUtils.h"
#include "strings/Strings.h"
#include "ui/Drawing.h"
#include "ui/Theme.h"
#include "vr/imgui/ImGuiKeyboard.h"
#include "vr/imgui/ImGuiPointer.h"
#include "vr/imgui/ImGuiThemeVR.h"
#include "vr/imgui/UIImGuiPanel.h"
#include "vr/vrui/UIButtonPanel.h"
#include "vr/vrui/UIContainer.h"
#include "vr/vrui/UIManager.h"
#include "vr/vrui/UIPanelStyle.h"
#include "vr/vrui/UITextPanel.h"

using namespace f4cf::vrui;
using cheats_tools::strings::g_strings;

namespace
{
    // the panel's size in vrui units, the design system's 24 x 15, which fScale makes larger
    constexpr float PANEL_WIDTH = cheats_tools::theme::PANEL_WIDTH / 48.0f;
    constexpr float PANEL_HEIGHT = cheats_tools::theme::PANEL_HEIGHT / 48.0f;

    // where it opens, Mods Config FO4 VR's: 40 game units under the eyes, tilted back 6 degrees, curved so its sides are
    // as far from the eyes as its middle, and put in front of the player again past 350 units away
    constexpr float PANEL_ELEVATION = -40.0f;
    constexpr float PANEL_TILT = 6.0f;
    constexpr float PANEL_CURVE = 1.0f;
    constexpr float RECENTER_DISTANCE = 350.0f;

    constexpr float WRIST_BUTTON_WIDTH = 3.0f;
    constexpr float WRIST_BUTTON_HEIGHT = 2.5f;
    constexpr float WRIST_BUTTON_TEXT_HEIGHT = 0.5f;
    constexpr float WRIST_TITLE_TEXT_HEIGHT = 0.75f;
    constexpr float WRIST_BUTTON_GAP = 0.5f;

    // the icons of the wrist buttons, under the mod's `Data\Textures\CheatsToolsFO4VR`: Exit is the framework's
    constexpr auto RESTORE_ICON = R"(vrui\restore.dds)";
    constexpr auto EXIT_ICON = R"(f4cf\vrui\exit.DDS)";
}

namespace cheats_tools
{
    /**
     * Makes the panel, dedicated as the mod's one ImGui panel, and puts it in front of the player, with its wrist buttons
     * hidden.
     */
    void GamePanel::createSurface()
    {
        _panel = std::make_shared<f4cf::imgui::UIImGuiPanel>("CheatsToolsFO4VR_Panel", PANEL_WIDTH, PANEL_HEIGHT);
        g_config.panelChanged = false;
        applyLook();
        // at this size it needs a texture of its own, and a list or a dialog opens inside it
        _panel->setDedicated(true);
        _panel->setInteractive(true);
        _panel->setContent([this] {
            _content.draw();
        });
        vrui::uiManager().attachPresetToWorldAtHMD(_panel, RECENTER_DISTANCE);
        createWristButtons();
    }

    /**
     * Takes the panel and its wrist buttons out of the world.
     */
    void GamePanel::destroySurface()
    {
        vrui::uiManager().detachElement(_panel, true);
        vrui::uiManager().detachElement(_wristButtons, true);
        _panel.reset();
        _wristButtons.reset();
    }

    /**
     * Hides the panel as it is, with the wrist buttons shown, or shows it again in front of the player.
     */
    void GamePanel::showMinimized(const bool minimized)
    {
        if (!minimized) {
            vrui::uiManager().recenterWorldElement(_panel);
        }
        _panel->setVisibility(!minimized);
        _wristButtons->setVisibility(minimized);
    }

    /**
     * Gives the framework the design system's theme, and the panel its look, its size and scale, and its place from
     * where it was put in front of the player. The curve's radius is in the panel's own units, so the curve is the same
     * at any scale and distance. Back closes the framework's keyboard.
     */
    void GamePanel::applyLook()
    {
        controls::get().setTheme(theme::designTheme());
        _panel->setStyle(imgui::panelStyle(controls::get().theme()));
        _panel->setSize(PANEL_WIDTH, PANEL_HEIGHT);
        _panel->setScale(g_config.panelScale);
        _panel->setPosition(0, g_config.panelDistance, PANEL_ELEVATION);
        _panel->setRotation(common::MatrixUtils::getMatrixFromEulerAnglesDegrees(PANEL_TILT, 0, 0));
        _panel->setCurveRadius(PANEL_CURVE * g_config.panelDistance / g_config.panelScale);
        vrui::uiManager().setWorldMoveBinding(g_config.moveBinding);
        f4cf::imgui::keyboard().setCloseBinding(g_config.backBinding);
    }

    /**
     * While the panel is shown: the recenter binding puts it in front of the player again.
     */
    void GamePanel::updateSurface()
    {
        if (input::controllers().check(g_config.recenterBinding)) {
            vrui::uiManager().recenterWorldElement(_panel);
        }
    }

    /**
     * The buttons on the offhand wrist under the panel's title, which show only while the panel is minimized: Restore
     * shows the panel again, and Exit closes it.
     */
    void GamePanel::createWristButtons()
    {
        const auto restoreButton = std::make_shared<UIButtonPanel>("CheatsToolsFO4VR_RestoreButton", WRIST_BUTTON_WIDTH, WRIST_BUTTON_HEIGHT);
        restoreButton->setTextHeight(WRIST_BUTTON_TEXT_HEIGHT);
        restoreButton->setImage(RESTORE_ICON);
        restoreButton->setBottomText(g_strings.get("wrist.restore"));
        restoreButton->setOnPressHandler([this](UIButtonPanel*) {
            _restoreRequested = true;
        });

        const auto exitButton = std::make_shared<UIButtonPanel>("CheatsToolsFO4VR_ExitButton", WRIST_BUTTON_WIDTH, WRIST_BUTTON_HEIGHT);
        exitButton->setTextHeight(WRIST_BUTTON_TEXT_HEIGHT);
        exitButton->setImage(EXIT_ICON);
        exitButton->setBottomText(g_strings.get("wrist.exit"));
        exitButton->setOnPressHandler([this](UIButtonPanel*) {
            _closeRequested = true;
        });

        const auto buttons = std::make_shared<UIContainer>("CheatsToolsFO4VR_WristButtonRow", UIContainerLayout::HorizontalCenter, WRIST_BUTTON_GAP);
        buttons->addElement(restoreButton);
        buttons->addElement(exitButton);

        const auto title = std::make_shared<UITextPanel>("CheatsToolsFO4VR_WristTitle");
        title->setStyle(UIPanelStyle{ .color = F4CF_PANEL_STYLE.color });
        title->setTextHeight(WRIST_TITLE_TEXT_HEIGHT);
        title->setContent([](std::vector<TextRow>& rows) {
            rows.emplace_back(g_strings.get("panel.title"), std::nullopt, f4cf::render::TextDecoration::Underline);
        });

        // the title over the buttons: a column stacks its rows from the bottom up
        _wristButtons = std::make_shared<UIContainer>("CheatsToolsFO4VR_WristButtons", UIContainerLayout::VerticalUp, WRIST_BUTTON_GAP);
        _wristButtons->addElement(buttons);
        _wristButtons->addElement(title);
        _wristButtons->setVisibility(false);
        vrui::uiManager().attachPresetToOffhandWrist(_wristButtons, common::MatrixUtils::getTransform(0, 0, 0, 0, 0, 0));
    }

    /**
     * Back on the hand that points at the panel, either hand: the game does not get the press, as the wand is the UI's
     * then, and a press while the player looks away is the game's. While the framework's keyboard is open, Back is its
     * close binding, not a step of the panel.
     */
    bool GamePanel::backPressed() const
    {
        const auto& pointer = f4cf::imgui::pointer().state();
        if (f4cf::imgui::keyboard().isOpen() || !pointer.canvas) {
            return false;
        }
        return input::controllers().check(g_config.backBinding, pointer.primaryHand ? input::Hand::Primary : input::Hand::Offhand);
    }
}
