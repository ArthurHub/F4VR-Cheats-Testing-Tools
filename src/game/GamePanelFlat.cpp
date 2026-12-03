#include "GamePanel.h"

#include "Config.h"
#include "core/game/GameUtils.h"
#include "core/imgui/ImGuiCanvas.h"
#include "core/imgui/ImGuiSettings.h"
#include "core/imgui/ImGuiTheme.h"
#include "flat/game/GameInput.h"
#include "flat/imgui/CanvasWindow.h"
#include "flat/render/ScreenSize.h"
#include "strings/Strings.h"
#include "ui/Drawing.h"
#include "ui/FlatPlacement.h"
#include "ui/Theme.h"

using cheats_tools::strings::g_strings;

namespace
{
    // Esc, by F4SE's code: Back, which the framework keeps from the game while the panel takes the input
    constexpr std::uint32_t ESCAPE_KEY = 0x1B;

    // the room the badge's content is laid out in, in layout pixels: more than it takes, so the canvas follows its content
    constexpr f4cf::imgui::CanvasSize BADGE_ROOM{ .width = 640.0f, .height = 320.0f };

    /**
     * The minimized panel's badge: the panel's title, and how to show it again.
     */
    void drawBadge()
    {
        using namespace cheats_tools::ui;
        ImGui::PushFont(nullptr, look().titleFontSize);
        ImGui::PushStyleColor(ImGuiCol_Text, colors().accent);
        ImGui::TextUnformatted(g_strings.get("panel.title").c_str());
        ImGui::PopStyleColor();
        ImGui::PopFont();
        ImGui::PushStyleColor(ImGuiCol_Text, colors().muted);
        ImGui::TextUnformatted(g_strings.get("badge.restore").c_str());
        ImGui::PopStyleColor();
    }
}

namespace cheats_tools
{
    /**
     * Puts the panel on the screen: a dedicated, interactive canvas that is a window the mouse moves and resizes, which
     * takes the mouse and the keys while it is shown, and the badge of the minimized panel, hidden. A drag of the window
     * is kept in the config, as shares of the screen.
     */
    void GamePanel::createSurface()
    {
        _panel = std::make_unique<f4cf::imgui::Canvas>("CheatsToolsFO4_Panel", static_cast<int>(ui::FLAT_PANEL_MIN_WIDTH), static_cast<int>(ui::FLAT_PANEL_MIN_HEIGHT));
        // at this size it needs a texture of its own, and a list or a dialog opens inside it
        _panel->setDedicated(true);
        _panel->setInteractive(true);
        f4cf::imgui::setWindow(*_panel,
            { .minSize = { .width = ui::FLAT_PANEL_MIN_WIDTH, .height = ui::FLAT_PANEL_MIN_HEIGHT },
                .onChanged =
                    [](const f4cf::imgui::CanvasRect& rect) {
                        const auto screen = f4cf::render::screenSize();
                        g_config.saveFlatPanel(ui::flatPanelShares(screen.width, screen.height, rect.left, rect.top, rect.width, rect.height));
                    },
                .dragsAllowed = {} });
        _panel->setContent([this] {
            _content.draw();
        });
        _panel->setPlacement([this](f4cf::imgui::CanvasPlacement& out) {
            return placePanel(out);
        });

        _badge = std::make_unique<f4cf::imgui::Canvas>("CheatsToolsFO4_Badge", static_cast<int>(BADGE_ROOM.width), static_cast<int>(BADGE_ROOM.height));
        _badge->setAvailableContentSize(BADGE_ROOM);
        _badge->setContent(drawBadge);
        _badge->setPlacement([this](f4cf::imgui::CanvasPlacement& out) {
            return placeBadge(out);
        });
        g_config.panelChanged = false;
        applyLook();
    }

    /**
     * Takes the panel and its badge off the screen.
     */
    void GamePanel::destroySurface()
    {
        _panel.reset();
        _badge.reset();
    }

    /**
     * Hides the panel as it is, with the badge shown, or shows it again where it was.
     */
    void GamePanel::showMinimized(const bool minimized)
    {
        _panel->setVisible(!minimized);
    }

    /**
     * Gives the framework the design system's theme, and the panel and the badge its look. The panel's size on the
     * screen follows the config each frame, in its placement.
     */
    void GamePanel::applyLook()
    {
        controls::get().setTheme(theme::designTheme());
        f4cf::imgui::dressCanvas(*_panel, controls::get().theme());
        f4cf::imgui::dressCanvas(*_badge, controls::get().theme());
    }

    /**
     * Nothing each frame: the panel's place and size follow the config in its placement.
     */
    void GamePanel::updateSurface()
    {}

    /**
     * A press of Esc or of the gamepad's B while the panel is shown: the framework keeps it from the game then, so it does
     * not open the pause menu as well.
     */
    bool GamePanel::backPressed() const
    {
        if (!_panel || !_panel->isVisible()) {
            return false;
        }
        const auto& input = f4cf::game::GameInput::get();
        return input.wasPressed(ESCAPE_KEY) || input.wasPressed(f4cf::game::GameInput::GAMEPAD_B);
    }

    /**
     * The panel's window from the config's shares of the screen, and its layout's size from it at the scale of its text
     * size, worked out each frame from the screen's size: the framework keeps it on the screen and at its least size.
     * The canvases are rasterized at that scale, so the text is sharp.
     */
    bool GamePanel::placePanel(f4cf::imgui::CanvasPlacement& out)
    {
        const auto screen = f4cf::render::screenSize();
        const auto window = ui::flatPanelWindow(screen.width, screen.height, g_config.flatPanel);
        _scale = window.scale;
        f4cf::imgui::setSupersample(_scale);
        _panel->setPixelSize(static_cast<int>(std::lround(window.width / _scale)), static_cast<int>(std::lround(window.height / _scale)));
        out.screenX = window.left;
        out.screenY = window.top;
        out.screenScale = _scale;
        return true;
    }

    /**
     * The badge at the top right of the screen, at the panel's scale, while the panel is minimized and no game menu takes
     * the input: not over the Pip-Boy, a terminal or the pause menu. It is sized to its content once that is measured,
     * and shown from then.
     */
    bool GamePanel::placeBadge(f4cf::imgui::CanvasPlacement& out)
    {
        if (!_minimized || f4cf::game::isGameMenuTakingInput()) {
            return false;
        }
        const auto& measured = _badge->measuredContentSize();
        if (measured) {
            const auto& padding = _badge->padding();
            const float edges = 2.0f * _badge->borderThickness();
            _badge->setPixelSize(static_cast<int>(std::ceil(measured->width + padding.left + padding.right + edges)),
                static_cast<int>(std::ceil(measured->height + padding.top + padding.bottom + edges)));
        }
        const auto screen = f4cf::render::screenSize();
        const auto placement = ui::flatBadgePlacement(screen.width, screen.height, static_cast<float>(_badge->pixelWidth()), _scale);
        out.screenX = placement.left;
        out.screenY = placement.top;
        out.screenScale = placement.scale;
        out.show = measured.has_value();
        return true;
    }
}
