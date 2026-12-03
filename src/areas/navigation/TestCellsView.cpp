#include "TestCellsView.h"

#include <algorithm>
#include <array>
#include <format>
#include <utility>

#include <imgui_internal.h>

#include "NavigationActions.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Targets.h"
#include "strings/Strings.h"
#include "ui/ActionRows.h"
#include "ui/Drawing.h"
#include "ui/Rows.h"

using cheats_tools::navigation::TEST_CELLS;
using cheats_tools::strings::g_strings;

namespace
{
    namespace controls = f4cf::imgui::controls;
    using cheats_tools::ui::colors;
    using cheats_tools::ui::look;
}

namespace cheats_tools::areas::navigation
{
    /**
     * The view of the table, each cell's editor ID folded once as words for the search.
     */
    TestCellsView::TestCellsView(TestCellsHost host)
        : _host(std::move(host))
    {
        for (const auto& cell : TEST_CELLS) {
            _folded.emplace_back(search::identifierWords(cell.editorId));
        }
    }

    /**
     * The list in the height given, in a scrolling pane of its own: under a folding heading per plugin where more than
     * one plugin's cells are listed, each cell a row a gap apart. With no cell it says the search found none, or that
     * the load order has none.
     */
    std::optional<ui::PointedRow> TestCellsView::draw(const float width, const float height)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        if (_stale) {
            refresh();
        }
        std::optional<ui::PointedRow> pointed;
        // the list reaches into the room of the content pane's scroll bar, which does not show, so its own scroll bar is
        // at the pane's edge, as the other lists'
        if (ImGui::BeginChild("TestCellRows", ImVec2(ImGui::GetContentRegionAvail().x, (std::max)(look().controlHeight, height)), ImGuiChildFlags_None, ImGuiWindowFlags_None)) {
            if (_shown.empty()) {
                ui::drawMutedText(g_strings.get(_query.empty() ? "testCells.none" : "testCells.nothingMatches"), controls::rowWidth());
            } else {
                // each heading a row high and right above its first cell, each cell a row and a gap, as the other lists
                const float rowWidth = controls::rowWidth();
                const float left = ImGui::GetCursorPosX();
                const float base = ImGui::GetCursorPosY();
                const bool folding = _sections.size() > 1;
                float y = 0.0f;
                for (const auto& section : _sections) {
                    if (folding) {
                        ImGui::SetCursorPos(ImVec2(left, base + y));
                        if (auto headingPointed = drawHeading(section, rowWidth)) {
                            pointed = std::move(headingPointed);
                        }
                        y += look().controlHeight;
                        if (folds().contains(section.plugin)) {
                            continue;
                        }
                    }
                    for (const auto place : section.cells) {
                        ImGui::SetCursorPos(ImVec2(left, base + y));
                        if (auto rowPointed = drawCell(place)) {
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
     * Keeps the panel's query, so the list shows only the cells it finds, and answers how many of the cells the load
     * order has match it, which the area list counts.
     */
    std::size_t TestCellsView::search(const search::SearchQuery& query)
    {
        _query = query;
        _searchFolded.clear();
        _stale = true;
        return query.empty() ? 0 : find(query).size();
    }

    void TestCellsView::shown([[maybe_unused]] const bool searching)
    {
        _stale = true;
    }

    /**
     * The places of the table's cells whose plugin the load order has and whose editor ID's words the query finds; every
     * one of them for an empty query. In the table's order.
     */
    std::vector<std::size_t> TestCellsView::find(const search::SearchQuery& query) const
    {
        std::vector<std::size_t> places;
        for (std::size_t place = 0; place < TEST_CELLS.size(); ++place) {
            if (_host.loaded(TEST_CELLS[place]) && (query.empty() || search::matchesName(query, _folded[place]))) {
                places.push_back(place);
            }
        }
        return places;
    }

    /**
     * Takes the list's cells again, by plugin in the table's order.
     */
    void TestCellsView::refresh()
    {
        _shown = find(_query);
        _sections.clear();
        for (const auto place : _shown) {
            const std::string plugin(TEST_CELLS[place].plugin);
            if (_sections.empty() || _sections.back().plugin != plugin) {
                _sections.push_back({ .plugin = plugin });
            }
            _sections.back().cells.push_back(place);
        }
        _stale = false;
    }

    /**
     * The plugins folded: those left folded, or while there is a query, those folded since it was typed, so a search
     * opens every plugin with a match and the folds left without one come back as it is cleared.
     */
    std::set<std::string>& TestCellsView::folds()
    {
        return _query.empty() ? _foldedPlugins : _searchFolded;
    }

    /**
     * A plugin's folding heading at the cursor, with how many cells it shows; a press folds or opens it.
     */
    std::optional<ui::PointedRow> TestCellsView::drawHeading(const Section& section, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const auto pos = ImGui::GetCursorScreenPos();
        auto& folded = folds();
        bool isFolded = folded.contains(section.plugin);
        ImGui::PushID(section.plugin.c_str());
        const auto row = controls::addFoldingRow("##section", isFolded);
        ImGui::PopID();
        if (row.pressed) {
            controls::get().pulse();
            if (isFolded) {
                folded.insert(section.plugin);
            } else {
                folded.erase(section.plugin);
            }
        }
        if (row.shown) {
            const std::array counts{ controls::MarkedCount{ .mark = controls::CountMark::None, .text = std::to_string(section.cells.size()), .color = colors().muted } };
            controls::drawFoldingHeading(section.plugin, pos, width, isFolded, counts);
            controls::targets().add(controls::target::ROW, "section:" + section.plugin, ImRect(pos, ImVec2(pos.x + width, pos.y + look().controlHeight)));
        }
        if (row.pointed) {
            pointed =
                ui::PointedRow{ .text = section.plugin, .help = g_strings.format(isFolded ? "testCells.section.helpFolded" : "testCells.section.help", section.cells.size()) };
        }
        return pointed;
    }

    /**
     * A cell's row at the cursor: its editor ID, Go pressed on its button only, as it goes through a loading screen, and
     * the favorite star in the slot. The help line says what the cell is for (`testCell.<editorID>.help`), and what Go
     * does.
     */
    std::optional<ui::PointedRow> TestCellsView::drawCell(const std::size_t place)
    {
        std::optional<ui::PointedRow> pointed;
        const auto& cell = TEST_CELLS[place];
        const std::string editorId(cell.editorId);
        const auto found = search::matchIdentifierRanges(_query, editorId);
        std::vector<controls::TextRange> ranges;
        for (const auto& range : found) {
            ranges.push_back({ .begin = range.begin, .end = range.end });
        }
        std::size_t stop = 0;
        const ui::RowFavorite favorite{ .action = GO_TEST_CELL, .params = { { "cell", std::string(editorId) } } };
        const auto drawn = ui::drawActionRow(ImGui::GetCursorScreenPos(),
            { .key = editorId,
                .label = editorId,
                .buttonText =
                    [](int) {
                        return g_strings.get(std::string("action.") + GO_TEST_CELL);
                    },
                .mark = _resultCell == place ? _result.mark() : controls::Mark::None,
                .found = ranges,
                .wholeRow = false,
                .favorite = &favorite },
            stop);
        if (drawn.pressed) {
            _result.set(_host.go(editorId));
            _resultCell = place;
        }
        if (_resultCell == place) {
            _result.follow(drawn.hovered);
        }
        if (drawn.onStar) {
            pointed = ui::favoritePointed();
        } else if (drawn.hovered) {
            ui::PointedRow pointedRow{ .text = editorId, .help = g_strings.get(std::format("testCell.{}.help", editorId)) + " " + g_strings.get("testCells.row.help") };
            if (_resultCell == place) {
                _result.tell(pointedRow);
            }
            pointed = std::move(pointedRow);
        }
        return pointed;
    }
}
