#include "FavoritesView.h"

#include <algorithm>
#include <array>
#include <ctime>
#include <format>
#include <utility>
#include <variant>

#include <imgui_internal.h>

#include "imgui/controls/Labelled.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Targets.h"
#include "navigation/Bookmarks.h"
#include "strings/Strings.h"
#include "ui/Drawing.h"
#include "ui/Rows.h"

using cheats_tools::favorites::Favorite;
using cheats_tools::favorites::FavoriteSection;
using cheats_tools::strings::g_strings;

namespace
{
    namespace controls = f4cf::imgui::controls;
    using cheats_tools::ui::colors;
    using cheats_tools::ui::look;

    int currentYear()
    {
        const auto now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        return local.tm_year + 1900;
    }

    /**
     * The int `count` of a favorite's parameters, the amount its verb says ("Add 25"), where it has one.
     */
    std::optional<int> countOf(const cheats_tools::actions::ParamValues& params)
    {
        const auto found = params.find("count");
        if (found == params.end()) {
            return std::nullopt;
        }
        const auto count = std::get_if<int>(&found->second);
        return count ? std::optional(*count) : std::nullopt;
    }
}

namespace cheats_tools::areas::favorites
{
    FavoritesView::FavoritesView(actions::ActionRegistry& registry, FavoritesHost host)
        : _registry(registry),
          _host(std::move(host))
    {}

    /**
     * The target key of a favorite's row, by its place in the file from 1, as `favorites.remove` takes it.
     */
    std::string FavoritesView::rowKey(const std::size_t place)
    {
        return std::format("favorite:{}", place + 1);
    }

    /**
     * The favorites in the height given, in a scrolling pane of its own, under a folding heading per area, each a row a
     * gap apart. With none it says how to make one, and where the file is not TOML what is wrong, in the list's place.
     */
    std::optional<ui::PointedRow> FavoritesView::draw(const float width, const float height)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        if (_stale) {
            refresh();
        }
        std::optional<ui::PointedRow> pointed;
        // the list reaches into the room of the content pane's scroll bar, which does not show, so its own scroll bar is
        // at the pane's edge, as the other lists'
        if (ImGui::BeginChild("FavoriteRows", ImVec2(ImGui::GetContentRegionAvail().x, (std::max)(look().controlHeight, height)), ImGuiChildFlags_None, ImGuiWindowFlags_None)) {
            if (!_read.error.empty()) {
                ui::drawMutedText(g_strings.format("favorites.page.fileError", _read.error), controls::rowWidth());
            } else if (_sections.empty()) {
                ui::drawMutedText(g_strings.get("favorites.page.none"), controls::rowWidth());
            } else {
                // each heading a row high and right above its first favorite, each favorite a row and a gap, as the
                // other lists
                const float rowWidth = controls::rowWidth();
                const float left = ImGui::GetCursorPosX();
                const float base = ImGui::GetCursorPosY();
                float y = 0.0f;
                for (const auto& section : _sections) {
                    ImGui::SetCursorPos(ImVec2(left, base + y));
                    if (auto headingPointed = drawHeading(section, rowWidth)) {
                        pointed = std::move(headingPointed);
                    }
                    y += look().controlHeight;
                    if (_folded.contains(section.area)) {
                        continue;
                    }
                    for (const auto place : section.favorites) {
                        ImGui::SetCursorPos(ImVec2(left, base + y));
                        if (auto rowPointed = drawFavorite(place)) {
                            pointed = std::move(rowPointed);
                        }
                        y += look().controlHeight + look().space2;
                    }
                }
                // the list's whole height, which its scroll bar is of
                ImGui::SetCursorPosY(base + y);
                ImGui::Dummy(ImVec2(0.0f, 0.0f));
            }
        }
        ImGui::EndChild();
        ImGui::SetCursorScreenPos(pos);
        ImGui::Dummy(ImVec2(width, height));
        return pointed;
    }

    /**
     * The page is shown: the file is read again on the next draw, so a hand edit shows and a favorite whose star was
     * pressed off is gone, and the rows' results are dropped.
     */
    void FavoritesView::shown([[maybe_unused]] const bool searching)
    {
        _stale = true;
        _results.clear();
    }

    /**
     * Reads the favorites again, by section, and asks why each cannot run.
     */
    void FavoritesView::refresh()
    {
        _read = _host.read ? _host.read() : cheats_tools::favorites::FavoritesRead();
        _sections = cheats_tools::favorites::favoriteSections(_read.favorites);
        _whyNot.clear();
        for (const auto& favorite : _read.favorites) {
            _whyNot.push_back(_registry.whyNot(favorite.action, favorite.params));
        }
        _stale = false;
    }

    /**
     * An area's folding heading at the cursor, its name and how many favorites it has; a press folds or opens it.
     */
    std::optional<ui::PointedRow> FavoritesView::drawHeading(const FavoriteSection& section, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const auto pos = ImGui::GetCursorScreenPos();
        bool isFolded = _folded.contains(section.area);
        const auto areaKey = "area." + section.area;
        const auto name = g_strings.has(areaKey) ? g_strings.get(areaKey) : section.area;
        ImGui::PushID(section.area.c_str());
        const auto row = controls::addFoldingRow("##section", isFolded);
        ImGui::PopID();
        if (row.pressed) {
            controls::get().pulse();
            if (isFolded) {
                _folded.insert(section.area);
            } else {
                _folded.erase(section.area);
            }
        }
        if (row.shown) {
            const std::array counts{ controls::MarkedCount{ .mark = controls::CountMark::None, .text = std::to_string(section.favorites.size()), .color = colors().muted } };
            controls::drawFoldingHeading(name, pos, width, isFolded, counts);
            controls::targets().add(controls::target::ROW, "section:" + section.area, ImRect(pos, ImVec2(pos.x + width, pos.y + look().controlHeight)));
        }
        if (row.pointed) {
            pointed = ui::PointedRow{ .text = name, .help = g_strings.format(isFolded ? "favorites.section.helpFolded" : "favorites.section.help", section.favorites.size()) };
        }
        return pointed;
    }

    /**
     * A favorite's row at the cursor, its action's own with the kept parameters, named as it was when kept: a switch
     * showing whether it is on, in amber with the dot while it is, a press flipping it; any other an action row with its
     * verb, pressed on its button only, as a Go goes through a loading screen. One that cannot run is disabled. Its star
     * removes it and puts it back, the row staying while the page is shown.
     */
    std::optional<ui::PointedRow> FavoritesView::drawFavorite(const std::size_t place)
    {
        const auto& favorite = _read.favorites[place];
        const auto action = _registry.find(favorite.action);
        const auto key = rowKey(place);
        const auto actionNameKey = "action." + favorite.action;
        const auto name = !favorite.name.empty() ? favorite.name : g_strings.has(actionNameKey) ? g_strings.get(actionNameKey) : favorite.action;
        const bool canRun = _whyNot[place].empty();
        const ui::RowFavorite star{ .action = favorite.action, .params = favorite.params, .name = favorite.name, .kept = favorite.kept };
        auto& result = _results[place];
        const auto onResult = [this, place](const actions::ActionResult& runResult) {
            _results[place].set(runResult);
        };

        bool hovered = false;
        bool onStar = false;
        if (action && action->actionClass == actions::ActionClass::Temporary && action->isOn) {
            const bool on = action->isOn();
            const auto rowPos = ImGui::GetCursorScreenPos();
            bool flipped = on;
            const auto offText = g_strings.get("row.off");
            const auto onText = g_strings.get("row.on");
            const bool pressed = controls::labelledSwitcher(name,
                flipped,
                { .mark = result.mark(), .tone = on ? controls::Tone::Warning : controls::Tone::Normal, .disabled = !canRun, .dot = on, .slot = ui::slotWidth(), .key = key },
                offText.c_str(),
                onText.c_str());
            hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
            onStar = ui::drawFavoriteStar(ui::slotBox(rowPos.x + controls::rowWidth(), rowPos.y), hovered, star, key);
            if (pressed && canRun) {
                _host.run(favorite.action, { { "on", !on } }, onResult);
            }
        } else {
            std::size_t stop = 0;
            const auto verbText = verb(favorite);
            const auto drawn = ui::drawActionRow(ImGui::GetCursorScreenPos(),
                { .key = key,
                    .label = name,
                    .buttonText =
                        [&verbText](int) {
                            return verbText;
                        },
                    .enabled = canRun,
                    .mark = result.mark(),
                    .wholeRow = false,
                    .favorite = &star },
                stop);
            hovered = drawn.hovered;
            onStar = drawn.onStar;
            if (drawn.pressed && canRun) {
                _host.run(favorite.action, favorite.params, onResult);
            }
        }
        result.follow(hovered);

        if (onStar) {
            return ui::favoritePointed();
        }
        if (!hovered) {
            return std::nullopt;
        }
        const auto stars = ui::favoriteStars();
        ui::PointedRow pointed{ .text = name, .help = rowHelp(place, stars && stars->isKept(star)) };
        result.tell(pointed);
        return pointed;
    }

    /**
     * The verb of a favorite's action row: its action's button text (`action.<id>.button`), with the amount of its
     * `count` where it has one ("Add 25"), else Run.
     */
    std::string FavoritesView::verb(const Favorite& favorite) const
    {
        const auto key = "action." + favorite.action + ".button";
        if (!g_strings.has(key)) {
            return g_strings.get("row.run");
        }
        // the defaults filled in, so a count left out of the file says the one it runs with
        const auto filled = _registry.favoriteParams(favorite.action, favorite.params);
        const auto values = std::get_if<actions::ParamValues>(&filled);
        const auto count = countOf(values ? *values : favorite.params);
        return count ? g_strings.format(key, *count) : g_strings.get(key);
    }

    /**
     * What the help line says of a favorite: why it cannot run; that it is no longer a favorite, while its row stays;
     * else when it was kept and that a press runs it, the year told where it is not this one.
     */
    std::string FavoritesView::rowHelp(const std::size_t place, const bool kept) const
    {
        if (!_whyNot[place].empty()) {
            return g_strings.format("favorites.row.cannotRun", _whyNot[place]);
        }
        if (!kept) {
            return g_strings.get("favorites.row.removed");
        }
        const auto time = cheats_tools::navigation::parseSaved(_read.favorites[place].kept);
        if (!time) {
            return g_strings.get("favorites.row.helpNoDate");
        }
        const auto month = g_strings.get(std::format("bookmarks.month.{}", time->month));
        const auto date = time->year == currentYear() ? g_strings.format("bookmarks.date", time->day, month) : g_strings.format("bookmarks.dateYear", time->day, month, time->year);
        return g_strings.format("favorites.row.help", date, std::format("{:02}:{:02}", time->hour, time->minute));
    }
}
