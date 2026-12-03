#include "PerksView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>
#include <utility>

#include <imgui_internal.h>

#include "PerkActions.h"

#include "imgui/controls/Labelled.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Sliders.h"
#include "imgui/controls/Targets.h"
#include "strings/Strings.h"
#include "ui/ActionRows.h"
#include "ui/Drawing.h"
#include "ui/Rows.h"

using cheats_tools::player::OTHER_SECTION;
using cheats_tools::player::Perk;
using cheats_tools::player::PerkChart;
using cheats_tools::player::SECTION_COUNT;
using cheats_tools::player::SECTION_IDS;
using cheats_tools::strings::g_strings;

namespace
{
    namespace controls = f4cf::imgui::controls;
    using cheats_tools::ui::colors;
    using cheats_tools::ui::look;

    /**
     * A perk's target key: its plugin and its first rank's form ID within it, as the perk's rank action takes it.
     */
    std::string perkKey(const Perk& perk)
    {
        return std::format("{}:0x{:X}", perk.plugin, perk.localId);
    }

    /**
     * A section's name, its heading's text: "page.player.perks.strength".
     */
    std::string sectionName(const std::size_t section)
    {
        return g_strings.get(std::format("page.player.perks.{}", SECTION_IDS[section]));
    }

    /**
     * A text that ends a sentence, a full stop added where it has no mark of its own.
     */
    std::string sentence(std::string text)
    {
        if (!text.empty() && text.back() != '.' && text.back() != '!' && text.back() != '?') {
            text += '.';
        }
        return text;
    }
}

namespace cheats_tools::areas::player
{
    /**
     * The list of the chart's perks in the height given. Before the game's data is loaded it says the perks are read
     * then.
     */
    std::optional<ui::PointedRow> PerksView::draw(const float width, const float height)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const auto chart = _host.chart();
        if (!chart) {
            ui::drawMutedText(g_strings.get("perks.notReadYet"), width);
            return std::nullopt;
        }
        if (_stale || _shownChart != chart) {
            refresh(*chart);
        }
        // the list reaches into the room of the content pane's scroll bar, which does not show, so its own scroll bar is
        // at the pane's edge, as the item browser's
        auto pointed = drawList(*chart, pos, ImGui::GetContentRegionAvail().x, (std::max)(look().controlHeight, height));
        ImGui::SetCursorScreenPos(pos);
        ImGui::Dummy(ImVec2(width, height));
        return pointed;
    }

    /**
     * Keeps the panel's query, so the list shows only the perks it finds, and answers how many perks of the chart match
     * it, which the area list counts. Asking reads the chart the first time.
     */
    std::size_t PerksView::search(const search::SearchQuery& query)
    {
        _query = query;
        _searchFolded.clear();
        _stale = true;
        if (query.empty()) {
            return 0;
        }
        const auto chart = _host.chart();
        return chart ? chart->find(std::nullopt, query).size() : 0;
    }

    void PerksView::shown([[maybe_unused]] const bool searching)
    {
        _stale = true;
    }

    /**
     * Takes the list's sections again: each section of the chart with the perks the query finds, a section with none
     * left out. A change of what it lists starts it at its top.
     */
    void PerksView::refresh(const PerkChart& chart)
    {
        _sections.clear();
        _shown.clear();
        for (std::size_t section = 0; section < SECTION_COUNT; ++section) {
            auto perks = chart.find(section, _query);
            if (perks.empty()) {
                continue;
            }
            _shown.insert(_shown.end(), perks.begin(), perks.end());
            _sections.push_back({ .section = section, .perks = std::move(perks) });
        }
        _shownChart = &chart;
        _stale = false;
        _scrollToTop = true;
    }

    std::set<std::size_t>& PerksView::folds()
    {
        return _query.empty() ? _folded : _searchFolded;
    }

    /**
     * The list in a scrolling pane of its own, by section: each section's folding heading, then its perks a row and a
     * gap apart, a folded section's left out. Only the lines in sight are drawn. With no perk it says the search found
     * none.
     */
    std::optional<ui::PointedRow> PerksView::drawList(const PerkChart& chart, const ImVec2& pos, const float width, const float height)
    {
        std::optional<ui::PointedRow> pointed;
        ImGui::SetCursorScreenPos(pos);
        if (ImGui::BeginChild("PerkRows", ImVec2(width, height), ImGuiChildFlags_None, ImGuiWindowFlags_None)) {
            if (std::exchange(_scrollToTop, false)) {
                ImGui::SetScrollY(0.0f);
            }
            if (_shown.empty()) {
                ui::drawMutedText(g_strings.get(_query.empty() ? "perks.none" : "perks.nothingMatches"), controls::rowWidth());
            } else {
                const float rowWidth = controls::rowWidth();
                const float left = ImGui::GetCursorPosX();
                const float base = ImGui::GetCursorPosY();
                const float top = ImGui::GetScrollY() - base;
                const float bottom = top + ImGui::GetWindowHeight();
                const auto inSight = [&](const float lineTop) {
                    return lineTop + look().controlHeight >= top && lineTop <= bottom;
                };
                float y = 0.0f;
                for (const auto& section : _sections) {
                    if (inSight(y)) {
                        ImGui::SetCursorPos(ImVec2(left, base + y));
                        if (auto headingPointed = drawHeading(section, rowWidth)) {
                            pointed = std::move(headingPointed);
                        }
                    }
                    y += look().controlHeight;
                    if (folds().contains(section.section)) {
                        continue;
                    }
                    for (const auto place : section.perks) {
                        if (inSight(y)) {
                            ImGui::SetCursorPos(ImVec2(left, base + y));
                            if (auto rowPointed = drawPerk(chart, place, rowWidth)) {
                                pointed = std::move(rowPointed);
                            }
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
        return pointed;
    }

    /**
     * A section's folding heading at the cursor, with how many perks it shows; a press folds or opens it.
     */
    std::optional<ui::PointedRow> PerksView::drawHeading(const Section& section, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const auto pos = ImGui::GetCursorScreenPos();
        const auto id = std::string(SECTION_IDS[section.section]);
        auto& foldedSections = folds();
        bool folded = foldedSections.contains(section.section);
        ImGui::PushID(id.c_str());
        const auto row = controls::addFoldingRow("##section", folded);
        ImGui::PopID();
        if (row.pressed) {
            controls::get().pulse();
            if (folded) {
                foldedSections.insert(section.section);
            } else {
                foldedSections.erase(section.section);
            }
        }
        const auto name = sectionName(section.section);
        if (row.shown) {
            const std::array counts{ controls::MarkedCount{ .mark = controls::CountMark::None, .text = std::to_string(section.perks.size()), .color = colors().muted } };
            controls::drawFoldingHeading(name, pos, width, folded, counts);
            controls::targets().add(controls::target::ROW, "section:" + id, ImRect(pos, ImVec2(pos.x + width, pos.y + look().controlHeight)));
        }
        if (row.pointed) {
            pointed = ui::PointedRow{ .text = name, .help = g_strings.format(folded ? "perks.section.helpFolded" : "perks.section.help", section.perks.size()) };
        }
        return pointed;
    }

    /**
     * A perk's row at the cursor: a switch for a perk of one rank, else a slider from 0 to its ranks, its value
     * "rank / ranks", set as it is let go or stepped; and the favorite star in the slot. Disabled while no player is
     * loaded. The help line describes the perk.
     */
    std::optional<ui::PointedRow> PerksView::drawPerk(const PerkChart& chart, const std::size_t place, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const auto& perk = chart.perks()[place];
        const auto key = perkKey(perk);
        const auto found = ui::foundIn(_query, perk.name);
        const auto rank = shownRank(perk, place);
        const int ranks = static_cast<int>(perk.ranks.size());
        const controls::Labelled row{ .mark = _resultPerk == place ? _result.mark() : controls::Mark::None,
            .disabled = !rank,
            .found = found,
            .slot = ui::slotWidth(),
            .key = key };
        const auto rowPos = ImGui::GetCursorScreenPos();
        if (ranks == 1) {
            bool on = rank.value_or(0) > 0;
            const auto offText = g_strings.get("row.off");
            const auto onText = g_strings.get("row.on");
            if (controls::labelledSwitcher(perk.name, on, row, offText.c_str(), onText.c_str()) && rank) {
                setRank(perk, place, on ? 1 : 0);
            }
        } else {
            float value = static_cast<float>(rank.value_or(0));
            const auto unit = std::format(" / {}", ranks);
            if (controls::labelledSlider(perk.name, value, { .min = 0.0f, .max = static_cast<float>(ranks), .step = 1.0f }, { .unit = unit }, row) && rank) {
                setRank(perk, place, static_cast<int>(std::lround(value)));
            }
        }
        const bool hovered = ImGui::IsItemHovered();
        const ui::RowFavorite favorite{ .action = PERK_RANK,
            .params = { { "perk", actions::FormRef{ .plugin = perk.plugin, .localId = perk.localId } }, { "rank", rank.value_or(0) } } };
        const bool onStar = ui::drawFavoriteStar(ui::slotBox(rowPos.x + width, rowPos.y), hovered, favorite, key);
        if (_resultPerk == place) {
            _result.follow(hovered);
        }
        if (onStar) {
            pointed = ui::favoritePointed();
        } else if (hovered) {
            ui::PointedRow pointedRow{ .text = perk.name, .help = help(perk, rank.value_or(0)) };
            if (_resultPerk == place) {
                _result.tell(pointedRow);
            }
            pointed = std::move(pointedRow);
        }
        return pointed;
    }

    /**
     * The rank a row shows: the game's, but the rank the row set while the game's read is still the one before, up to
     * SET_RANK_SECONDS. None while no player is loaded.
     */
    std::optional<int> PerksView::shownRank(const Perk& perk, const std::size_t place)
    {
        const auto read = _host.rank(perk);
        if (const auto set = _setRanks.find(place); set != _setRanks.end()) {
            if (read && *read != set->second.rank && ImGui::GetTime() - set->second.time < SET_RANK_SECONDS) {
                return set->second.rank;
            }
            _setRanks.erase(set);
        }
        return read;
    }

    /**
     * Sets a perk's rank through the host, as the row's change does. A rank set is shown until the game's read agrees,
     * with no mark, as a value's change; a change not made keeps its result with the row.
     */
    void PerksView::setRank(const Perk& perk, const std::size_t place, const int rank)
    {
        auto result = _host.setRank(perk, rank);
        if (result.isDone()) {
            _setRanks[place] = { .rank = rank, .time = ImGui::GetTime() };
            if (_resultPerk == place) {
                _resultPerk.reset();
            }
            return;
        }
        _result.set(std::move(result));
        _resultPerk = place;
    }

    /**
     * The help line of a perk's row: its rank, the SPECIAL it needs, the next rank's text with the level it needs (the
     * last rank's at the top), and its plugin. "Rank 0 of 5, needs Strength 2. Rank 1: Melee weapons do 20% more
     * damage. From Fallout4.esm."
     */
    std::string PerksView::help(const Perk& perk, const int rank) const
    {
        const int ranks = static_cast<int>(perk.ranks.size());
        auto text = g_strings.format("perks.row.rank", rank, ranks);
        if (perk.section != OTHER_SECTION && perk.specialValue > 0) {
            text += g_strings.format("perks.row.needs", sectionName(perk.section), perk.specialValue);
        }
        text += ".";
        if (ranks > 0) {
            const int about = (std::min)(rank + 1, ranks);
            const auto place = static_cast<std::size_t>(about - 1);
            if (auto rankText = _host.rankText(perk.ranks[place]); !rankText.empty()) {
                const int level = place < perk.levels.size() ? perk.levels[place] : 0;
                rankText = sentence(std::move(rankText));
                text += " " + (about > rank && level > 0 ? g_strings.format("perks.row.nextAtLevel", about, level, rankText) : g_strings.format("perks.row.next", about, rankText));
            }
        }
        return text + " " + g_strings.format("perks.row.from", perk.plugin);
    }
}
