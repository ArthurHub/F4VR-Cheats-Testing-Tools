#include "GamePanel.h"

#include "Config.h"
#include "areas/actors/ActorActions.h"
#include "areas/developer/SessionActions.h"
#include "core/common/MatrixUtils.h"
#include "core/modsconfig/ModsConfigFO4Api.h"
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

    // the quick launch entry's function, by its name, which a button of the config spec can run too
    constexpr auto OPEN_PANEL_FUNCTION = "openPanel";

    constexpr std::string_view MAIN_MENU = "MainMenu";

    bool isPlayerLoaded()
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        return player && player->loadedData;
    }
}

namespace cheats_tools
{
    /**
     * Hosts the panel's content, whose Minimize and Close are asked of the frame update.
     */
    GamePanel::GamePanel(ui::ToolPanel& content)
        : _content(content)
    {
        _content.setActions({ .minimize =
                                  [this] {
                                      _minimizeRequested = true;
                                  },
            .close =
                [this] {
                    _closeRequested = true;
                },
            .saveBlocked = areas::developer::isSurvival,
            .spawnStates = areas::actors::spawnStates });
    }

    /**
     * Adds the mod's entry to Mods Config FO4 VR's quick launch, the only way to open the panel: a press closes the menu
     * and opens the panel on the front page. Before a game is loaded it is refused. Called at load, before Mods Config's
     * client connects, which gives it the entry; without Mods Config FO4 VR nothing is called.
     */
    void GamePanel::registerQuickLaunch()
    {
        using namespace mods_config::api;
        ModsConfigFO4Client::get().addQuickLaunch(OPEN_PANEL_FUNCTION,
            { .text = g_strings.get("quickLaunch.text"), .help = g_strings.get("quickLaunch.help"), .buttonText = g_strings.get("quickLaunch.button") },
            [this](const Params&) {
                if (!isPlayerLoaded()) {
                    return FunctionResult{ .done = false, .message = g_strings.get("quickLaunch.notLoaded") };
                }
                _openRequested = true;
                ModsConfigFO4Client::get().closeMenu();
                return FunctionResult{ .done = true };
            });
    }

    /**
     * Once, when the game finished loading: the main menu closes the panel, as the world it acts on is left, and so does
     * a loading screen, but for a minimized panel, or one a move asked to minimize: a Go's loading screen leaves it on
     * the wrist, so Restore brings it back on its page. A save load still closes it (the mod's onGameSessionLoaded). The
     * event comes on the game thread, between frames.
     */
    void GamePanel::onGameLoaded()
    {
        _gameMenus.init([this](const std::string& menu, const bool opened) {
            if (!opened || !isOpen() || (menu != RE::LoadingMenu::MENU_NAME && menu != MAIN_MENU)) {
                return;
            }
            if (menu == RE::LoadingMenu::MENU_NAME && (_minimized || _minimizeRequested)) {
                if (std::exchange(_minimizeRequested, false)) {
                    setMinimized(true);
                }
                logger::info("{} opened: the panel stays minimized", menu);
                return;
            }
            logger::info("{} opened: close the panel", menu);
            close();
        });
    }

    /**
     * Does what a press asked since the last frame: open, or show a minimized panel again; close; minimize; restore.
     * Then, while the panel is shown, Back on the hand that points at it goes one step back, and closes the panel from
     * the front page, and the recenter binding puts it in front of the player again. A change of the config is taken
     * here too.
     */
    void GamePanel::onFrameUpdate()
    {
        if (std::exchange(_openRequested, false)) {
            show();
        }
        if (!isOpen()) {
            return;
        }
        if (g_config.panelChanged.exchange(false)) {
            applyLook();
        }
        if (std::exchange(_closeRequested, false)) {
            close();
            return;
        }
        if (std::exchange(_minimizeRequested, false)) {
            setMinimized(true);
        }
        if (std::exchange(_restoreRequested, false)) {
            setMinimized(false);
        }
        if (_minimized) {
            return;
        }
        if (backPressed() && !_content.back()) {
            close();
            return;
        }
        if (input::controllers().check(g_config.recenterBinding)) {
            vrui::uiManager().recenterWorldElement(_panel);
        }
    }

    /**
     * Opens the panel on the front page, or shows it again while minimized, at once: for a caller on the game thread
     * between frames, as the frame update and devbench. Refused, false, while no game is loaded.
     */
    bool GamePanel::show()
    {
        if (!isPlayerLoaded()) {
            return false;
        }
        if (!isOpen()) {
            open();
        } else if (_minimized) {
            setMinimized(false);
        }
        return true;
    }

    /**
     * Asks the frame update to minimize the panel, as a move the player made from it is done: a press of Go runs while
     * the panel's frame is built. A loading screen that comes first minimizes it at once (onGameLoaded's listener).
     * Nothing while the panel is closed or already minimized.
     */
    void GamePanel::minimizeForMove()
    {
        if (isOpen() && !_minimized) {
            _minimizeRequested = true;
        }
    }

    /**
     * Closes the panel and its wrist buttons. The next open starts on the front page.
     */
    void GamePanel::close()
    {
        if (!isOpen()) {
            return;
        }
        logger::info("Close the panel");
        vrui::uiManager().detachElement(_panel, true);
        vrui::uiManager().detachElement(_wristButtons, true);
        _panel.reset();
        _wristButtons.reset();
        _minimized = false;
        _closeRequested = _minimizeRequested = _restoreRequested = false;
    }

    /**
     * Makes the panel, dedicated as the mod's one ImGui panel, and puts it in front of the player on the front page, with
     * its wrist buttons hidden.
     */
    void GamePanel::open()
    {
        logger::info("Open the panel");
        _content.reset();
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
        _minimized = false;
        if (_openListener) {
            _openListener();
        }
    }

    /**
     * Hides the panel as it is, with the wrist buttons shown, or shows it again in front of the player.
     */
    void GamePanel::setMinimized(const bool minimized)
    {
        if (minimized) {
            _content.dropConfirmation();
        } else {
            vrui::uiManager().recenterWorldElement(_panel);
        }
        _panel->setVisibility(!minimized);
        _wristButtons->setVisibility(minimized);
        _minimized = minimized;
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
