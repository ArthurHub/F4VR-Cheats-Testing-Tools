#include "ItemBrowserView.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <set>
#include <utility>

#include <imgui_internal.h>

#include "ItemActions.h"
#include "imgui/controls/Choices.h"
#include "imgui/controls/Frames.h"
#include "imgui/controls/Labelled.h"
#include "imgui/controls/Marks.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Sliders.h"
#include "imgui/controls/Targets.h"
#include "imgui/controls/Text.h"
#include "imgui/controls/TextInputs.h"
#include "perf/Perf.h"
#include "strings/Strings.h"
#include "ui/Drawing.h"
#include "ui/Rows.h"

using cheat_tools_vr::items::ItemIndex;
using cheat_tools_vr::items::ItemSource;
using cheat_tools_vr::strings::g_strings;

namespace
{
    namespace controls = f4cf::imgui::controls;
    using cheat_tools_vr::ui::colors;
    using cheat_tools_vr::ui::look;
    using cheat_tools_vr::ui::slotWidth;

    // the keys of the pinned rows: their texts, and their targets
    constexpr auto FROM_KEY = "items.from";
    constexpr auto TYPE_KEY = "items.type";
    constexpr auto EACH_KEY = "items.each";
    constexpr auto FILTERS_KEY = "items.filters";

    // the most digits of an exact amount
    constexpr int EXACT_MAX_LENGTH = 7;

    // a group's name in the Type list stands in from its type's
    constexpr auto GROUP_INDENT = "    ";

    /**
     * Where a query matched a name, as the framework's controls underline it.
     */
    std::vector<controls::TextRange> foundIn(const cheat_tools_vr::search::SearchQuery& query, const std::string_view name)
    {
        std::vector<controls::TextRange> ranges;
        if (!query.empty()) {
            for (const auto& range : cheat_tools_vr::search::matchRanges(query, name)) {
                ranges.push_back({ .begin = range.begin, .end = range.end });
            }
        }
        return ranges;
    }

    /**
     * An item's target key: its plugin and its form ID within it, as Add takes it.
     */
    std::string itemKey(const ItemIndex& index, const cheat_tools_vr::items::ItemEntry& entry)
    {
        return std::format("{}:0x{:X}", index.plugins()[entry.plugin].name, index.localId(entry));
    }

    /**
     * A text with its first letter in lower case, as a type's name inside a sentence: "Fallout4.esm's weapons".
     */
    std::string lowerFirst(std::string text)
    {
        if (!text.empty() && text[0] >= 'A' && text[0] <= 'Z') {
            text[0] = static_cast<char>(text[0] + ('a' - 'A'));
        }
        return text;
    }

    /**
     * The mark after a row's name for the last Add's result: the info mark until it is read, the hollow triangle for a
     * refusal and the filled one for a failure, which stay.
     */
    controls::Mark resultMark(const cheat_tools_vr::actions::ResultStatus status, const bool read)
    {
        switch (status) {
        case cheat_tools_vr::actions::ResultStatus::Done:
            return read ? controls::Mark::None : controls::Mark::Info;
        case cheat_tools_vr::actions::ResultStatus::Refused:
            return controls::Mark::Warning;
        default:
            return controls::Mark::Error;
        }
    }
}

namespace cheat_tools_vr::areas::items
{
    /**
     * The filters' folding heading, under it From, Type and Each of the n listed while it is open, then the list of
     * their items in the height left. Before the game's data is loaded it says the items are read then. The list is
     * drawn first, so a list From or Type opens is over it.
     */
    std::optional<ui::PointedRow> ItemBrowserView::draw(const float width, const float height)
    {
        const auto pos = ImGui::GetCursorScreenPos();
        const auto index = _host.index();
        if (!index) {
            drawMuted(g_strings.get("items.notReadYet"), width);
            return std::nullopt;
        }
        if (_stale || _shownIndex != index || _shownRevision != index->revision()) {
            refresh(*index);
        }

        // the pinned rows stand further apart than the list's rows, as the design's, a row and a gap under the heading;
        // the rule is a gap under the last of them, or under the heading while it is folded
        const float rowStep = look().controlHeight + look().space2 * 2.0f;
        const float pinnedTop = pos.y + look().controlHeight + look().space2;
        const float ruleTop = _filtersFolded ? pos.y + rowStep : pinnedTop + rowStep * 3.0f;
        const float listTop = ruleTop + look().frameBorderSize + look().space2;
        // the list reaches into the room of the content pane's scroll bar, which does not show, so its rows end where
        // the pinned rows end and its own scroll bar is at the pane's edge
        const float listWidth = ImGui::GetContentRegionAvail().x;
        ImGui::GetWindowDrawList()->AddLine(ImVec2(pos.x, ruleTop), ImVec2(pos.x + listWidth, ruleTop), colors().rule, look().frameBorderSize);
        auto pointed = drawItems(*index, ImVec2(pos.x, listTop), listWidth, std::max(rowStep, height - (listTop - pos.y)));

        if (!_filtersFolded) {
            if (auto each = drawEach(*index, ImVec2(pos.x, pinnedTop + rowStep * 2.0f), width)) {
                pointed = std::move(each);
            }
            const auto fromHelp = g_strings.format("items.from.help", index->count(_source, 0));
            if (auto from = drawChoice(FROM_KEY, ImVec2(pos.x, pinnedTop), width, _source, _sourcePlaces, _sourceNames, _sourceCounts, _sourceLeads, 0, fromHelp)) {
                pointed = std::move(from);
            }
            const auto typeHelp = g_strings.format("items.type.help", index->count(_source, _filter));
            if (auto type =
                    drawChoice(TYPE_KEY, ImVec2(pos.x, pinnedTop + rowStep), width, _filter, _filterPlaces, _filterNames, _filterCounts, _filterLeads, std::nullopt, typeHelp)) {
                pointed = std::move(type);
            }
        }
        if (auto heading = drawFiltersHeading(pos, width)) {
            pointed = std::move(heading);
        }
        if (_stale) {
            refresh(*index);
        }

        ImGui::SetCursorScreenPos(pos);
        ImGui::Dummy(ImVec2(width, height));
        return pointed;
    }

    /**
     * Keeps the panel's query, so the list shows only the items it finds, and answers how many items of the whole load
     * order match it, which the area list counts. Asking reads the items the first time.
     */
    std::size_t ItemBrowserView::search(const search::SearchQuery& query)
    {
        F4CF_PERF_SCOPE("ItemBrowserView::search");
        _query = query;
        _searchFolded.clear();
        _stale = true;
        if (query.empty()) {
            return 0;
        }
        const auto index = _host.index();
        return index ? index->find(0, 0, query).size() : 0;
    }

    /**
     * Opened by a search, the browser shows what it found in every plugin, as the area list counted it.
     */
    void ItemBrowserView::shown(const bool searching)
    {
        if (searching) {
            _source = 0;
        }
        _stale = true;
    }

    void ItemBrowserView::setSource(const std::size_t source)
    {
        _source = source;
        _stale = true;
    }

    void ItemBrowserView::setFilter(const std::size_t filter)
    {
        _filter = filter;
        _stale = true;
    }

    /**
     * Takes the list's items again, and the From and Type lists' texts: each source with how many items it has of the
     * type and a plugin's load-order index, each type and group with how many the source has of it. Each list shows
     * its first, the chosen one and those with items. A source or a type the index does not have is the first.
     */
    void ItemBrowserView::refresh(const ItemIndex& index)
    {
        _shownIndex = &index;
        _shownRevision = index.revision();
        _stale = false;
        _scrollToTop = true;
        if (_source >= index.sources().size()) {
            _source = 0;
        }
        if (_filter >= index.filters().size()) {
            _filter = 0;
        }
        _shown = index.find(_source, _filter, _query);
        buildSections(index);

        _sourceNames.clear();
        _sourceCounts.clear();
        _sourceLeads.clear();
        _sourcePlaces.clear();
        for (std::size_t place = 0; place < index.sources().size(); ++place) {
            const auto& source = index.sources()[place];
            if (place == 0 || place == _source || index.count(place, _filter) > 0) {
                _sourcePlaces.push_back(place);
            }
            if (source.kind == ItemSource::Kind::AllPlugins) {
                _sourceNames.push_back(g_strings.get("items.source.all"));
                _sourceLeads.emplace_back();
            } else {
                const auto& plugin = index.plugins()[source.plugin];
                _sourceNames.push_back(plugin.name);
                _sourceLeads.push_back(plugin.light ? std::format("FE:{:03X}", plugin.index) : std::format("{:02X}", plugin.index));
            }
            _sourceCounts.push_back(std::to_string(index.count(place, _filter)));
        }

        _filterNames.clear();
        _filterCounts.clear();
        _filterPlaces.clear();
        // no lead, so the chosen type shows no check, as From's plugins show their load-order index
        _filterLeads.assign(index.filters().size(), std::string());
        for (std::size_t place = 0; place < index.filters().size(); ++place) {
            const auto& filter = index.filters()[place];
            if (!filter.type) {
                _filterNames.push_back(g_strings.get("items.type.all"));
            } else if (filter.group) {
                _filterNames.push_back(GROUP_INDENT + g_strings.get("items.group." + index.groups()[*filter.group].id));
            } else {
                _filterNames.push_back(g_strings.get("items.type." + std::string(cheat_tools_vr::items::itemTypeId(*filter.type))));
            }
            _filterCounts.push_back(std::to_string(index.count(_source, place)));
            if (place == 0 || place == _filter || index.count(_source, place) > 0) {
                _filterPlaces.push_back(place);
            }
        }
    }

    /**
     * A row of a choice pinned above the list, From or Type: its name, and a dropdown in the control column with the
     * chosen option's name, without the indent of a group, and its count. Its list has the options of the places given,
     * each with how many items it has, a lead before it where it has one, and a rule after the option given. The texts
     * are by place. A press on the row opens the list; picking an option takes the list's items again.
     */
    std::optional<ui::PointedRow> ItemBrowserView::drawChoice(const char* key, const ImVec2& pos, const float width, std::size_t& chosen, const std::vector<std::size_t>& places,
        const std::vector<std::string>& names, const std::vector<std::string>& counts, const std::vector<std::string>& leads, const std::optional<std::size_t> ruleAfter,
        const std::string& help)
    {
        std::optional<ui::PointedRow> pointed;
        ImGui::SetCursorScreenPos(pos);
        ImGui::PushID(key);
        const auto listId = ImGui::GetID("##list");
        const auto row = controls::addRow(true);
        const float right = pos.x + width;
        const auto box = controls::controlBox(right - slotWidth() - controls::CONTROL_COLUMN_WIDTH, pos.y, controls::CONTROL_COLUMN_WIDTH);
        if (row.pressed) {
            controls::get().pulse();
            ImGui::OpenPopupEx(listId);
        }
        const auto label = g_strings.get(key);
        if (row.shown) {
            controls::drawRowLabel(pos, box.Min.x - look().space3, label);
            std::string chosenName = chosen < names.size() ? names[chosen] : std::string();
            chosenName.erase(0, chosenName.find_first_not_of(' '));
            controls::drawDropdown(box,
                chosenName,
                {},
                controls::Tone::Normal,
                ImGui::IsPopupOpen(listId, ImGuiPopupFlags_None),
                chosen < counts.size() ? counts[chosen] : std::string());
            controls::targets().add(controls::target::ROW, key, ImRect(pos, ImVec2(right, pos.y + look().controlHeight)));
        }
        if (row.pointed) {
            pointed = ui::PointedRow{ .text = label, .help = help };
        }

        std::vector<std::string_view> texts;
        std::vector<std::string_view> details;
        std::vector<std::string_view> leadTexts;
        std::optional<std::size_t> chosenOption;
        for (const auto place : places) {
            if (place == chosen) {
                chosenOption = texts.size();
            }
            texts.emplace_back(names[place]);
            details.emplace_back(place < counts.size() ? counts[place] : std::string_view());
            if (!leads.empty()) {
                leadTexts.emplace_back(place < leads.size() ? leads[place] : std::string_view());
            }
        }
        const auto drawn = controls::drawList(listId, box, texts, chosenOption, {}, { .details = details, .leads = leadTexts, .ruleAfter = ruleAfter });
        if (drawn.pointed && *drawn.pointed < places.size()) {
            pointed = ui::PointedRow{ .text = label, .help = std::string(texts[*drawn.pointed]) };
        }
        if (drawn.picked && *drawn.picked < places.size() && places[*drawn.picked] != chosen) {
            chosen = places[*drawn.picked];
            _stale = true;
        }
        ImGui::PopID();
        return pointed;
    }

    /**
     * Each of the n listed: its name counts the items the list shows, and its amount control, a slider over its stops
     * with Add n each in the value's place, adds that amount of every one of them through Add each. Disabled with none
     * listed, or more than Add each takes at once, which the help line says.
     */
    std::optional<ui::PointedRow> ItemBrowserView::drawEach(const ItemIndex& index, const ImVec2& pos, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const auto listed = _shown.size();
        const bool enabled = listed > 0 && listed <= MAX_ADD_EACH;
        ImGui::SetCursorScreenPos(pos);
        ImGui::PushID(EACH_KEY);
        const float rowRight = pos.x + width;
        const float right = rowRight - slotWidth();
        const auto& io = ImGui::GetIO();
        ImGui::BeginDisabled(!enabled);
        const auto row = controls::addRow(enabled);
        const bool hovered = ImGui::IsMouseHoveringRect(pos, ImVec2(rowRight, pos.y + look().controlHeight)) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
        const controls::SliderLayout layout;
        const auto button = controls::controlBox(right - layout.valueWidth, pos.y, layout.valueWidth);
        const bool onButton = row.pointed && button.Contains(io.MousePos);
        const auto star = ui::slotBox(rowRight, pos.y);
        const bool onStar = hovered && star.Contains(io.MousePos);
        const controls::SliderRow sliderRow{ .pointed = row.pointed, .started = row.started && !onButton, .held = row.held && !button.Contains(io.MouseClickedPos[0]) };
        const auto amountId = ImGui::GetID("amount");
        const controls::SliderRange range{ .min = 0.0f, .max = static_cast<float>(EACH_STOPS.size() - 1), .step = 1.0f };
        const auto edit = controls::sliderEdit(amountId, right, pos.y, sliderRow, static_cast<float>(_eachStop), range, layout);
        const auto shownStop = std::clamp<std::size_t>(static_cast<std::size_t>(std::lround(edit.value)), 0, EACH_STOPS.size() - 1);
        if (edit.write) {
            _eachStop = shownStop;
        }
        if (edit.pulse) {
            controls::get().pulse();
        }
        const int amount = EACH_STOPS[shownStop];
        if (row.pressed && onButton && button.Contains(io.MouseClickedPos[0]) && enabled) {
            const auto sourceId = _source == 0 ? std::string("all") : index.plugins()[index.sources()[_source].plugin].name;
            _eachResult = _host.addEach(sourceId, index.filterId(_filter), _query.text(), amount);
            _eachPointed = false;
            _eachRead = false;
        }
        if (_eachResult) {
            if (hovered) {
                _eachPointed = true;
            } else if (_eachPointed) {
                _eachRead = true;
            }
        }
        const auto label = g_strings.format("items.each.name", listed);
        if (row.shown) {
            const float sliderLeft = controls::drawSlider(amountId, right, pos.y, sliderRow, edit.value, range, controls::Tone::Normal, {}, layout);
            controls::drawButtonFrame(button, onButton, row.held && button.Contains(io.MouseClickedPos[0]));
            const auto text = g_strings.format("items.each.button", amount);
            const float fontSize = controls::textWidth(text) + look().space2 * 2.0f > button.GetWidth() ? look().detailFontSize : look().bodyFontSize;
            ImGui::PushFont(nullptr, fontSize);
            const float textWidth = controls::textWidth(text);
            const float textLeft = button.Min.x + std::max(0.0f, (button.GetWidth() - textWidth) * 0.5f);
            controls::drawText(textLeft, button.Max.x, button.Min.y, button.GetHeight(), controls::get().tone(controls::Tone::Normal).color, text);
            ImGui::PopFont();
            const auto mark = _eachResult ? resultMark(_eachResult->status, _eachRead) : controls::Mark::None;
            controls::drawRowLabel(pos, sliderLeft - look().space3, label, mark);
            ui::drawFavoriteStar(star, onStar);
            controls::targets().add(controls::target::ROW, EACH_KEY, ImRect(pos, ImVec2(rowRight, pos.y + look().controlHeight)));
        }
        ImGui::EndDisabled();
        if (onStar) {
            pointed = ui::favoritePointed();
        } else if (hovered) {
            std::string help;
            if (listed == 0) {
                help = g_strings.get("items.each.helpNone");
            } else if (listed > MAX_ADD_EACH) {
                help = g_strings.format("items.each.helpTooMany", listed, MAX_ADD_EACH);
            } else {
                std::string typeName = _filter < _filterNames.size() ? _filterNames[_filter] : std::string();
                typeName.erase(0, typeName.find_first_not_of(' '));
                typeName = _filter == 0 ? g_strings.get("items.each.items") : lowerFirst(typeName);
                help = _source == 0 ? g_strings.format("items.each.helpAll", typeName, MAX_ADD_EACH)
                                    : g_strings.format("items.each.help", _sourceNames[_source], typeName, MAX_ADD_EACH);
            }
            ui::PointedRow pointedRow{ .text = label, .help = help };
            if (_eachResult) {
                pointedRow.result = _eachResult->message;
                pointedRow.status = _eachResult->status;
            }
            pointed = std::move(pointedRow);
        }
        ImGui::PopID();
        return pointed;
    }

    /**
     * The sections of the list, by the source and the type: by type with Type All, by group with a type chosen and
     * Other for the items in none of its groups, or the chosen group alone. A section with no items is left out.
     */
    void ItemBrowserView::buildSections(const ItemIndex& index)
    {
        _sections.clear();
        const auto& by = index.filters()[_filter];
        const auto add = [this](std::string key, std::string name, const auto& isIn) {
            Section section{ .key = std::move(key), .name = std::move(name) };
            for (const auto item : _shown) {
                if (isIn(item)) {
                    section.items.push_back(item);
                }
            }
            if (!section.items.empty()) {
                _sections.push_back(std::move(section));
            }
        };
        const auto groupName = [&](const std::size_t group) {
            return g_strings.get("items.group." + index.groups()[group].id);
        };
        if (!by.type) {
            for (const auto type : cheat_tools_vr::items::ITEM_TYPES) {
                const std::string id(cheat_tools_vr::items::itemTypeId(type));
                add(id, g_strings.get("items.type." + id), [&](const std::size_t item) {
                    return index.entries()[item].type == type;
                });
            }
        } else if (by.group) {
            add(index.groups()[*by.group].id, groupName(*by.group), [](std::size_t) {
                return true;
            });
        } else {
            std::uint64_t typeGroups = 0;
            for (std::size_t group = 0; group < index.groups().size(); ++group) {
                if (index.groups()[group].type != *by.type) {
                    continue;
                }
                typeGroups |= 1ull << group;
                add(index.groups()[group].id, groupName(group), [&](const std::size_t item) {
                    return (index.entries()[item].groups >> group & 1) != 0;
                });
            }
            add("other", g_strings.get("items.section.other"), [&](const std::size_t item) {
                return (index.entries()[item].groups & typeGroups) == 0;
            });
        }
    }

    /**
     * The keys of the folded sections: those left folded, or while there is a query, those folded since it was typed,
     * so a search opens every section with a match and the folds left without one come back as it is cleared.
     */
    std::set<std::string>& ItemBrowserView::folds()
    {
        return _query.empty() ? _folded : _searchFolded;
    }

    /**
     * The filters' folding heading, at the top: what they choose, "Fallout4.esm · Weapons", and how many items the
     * list holds. A press folds From, Type and Each of the n listed away, so more of the list fits, or opens them.
     */
    std::optional<ui::PointedRow> ItemBrowserView::drawFiltersHeading(const ImVec2& pos, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        ImGui::SetCursorScreenPos(pos);
        std::string typeName = _filter < _filterNames.size() ? _filterNames[_filter] : std::string();
        typeName.erase(0, typeName.find_first_not_of(' '));
        const auto text = std::format("{} \xC2\xB7 {}", _source < _sourceNames.size() ? _sourceNames[_source] : std::string(), typeName);
        const auto row = controls::addFoldingRow("##filters", _filtersFolded);
        if (row.pressed) {
            controls::get().pulse();
        }
        if (row.shown) {
            const std::array counts{ controls::MarkedCount{ .mark = controls::CountMark::None, .text = std::to_string(_shown.size()), .color = colors().muted } };
            controls::drawFoldingHeading(text, pos, width, _filtersFolded, counts);
            controls::targets().add(controls::target::ROW, FILTERS_KEY, ImRect(pos, ImVec2(pos.x + width, pos.y + look().controlHeight)));
        }
        if (row.pointed) {
            pointed = ui::PointedRow{ .text = text, .help = g_strings.get(_filtersFolded ? "items.filters.helpFolded" : "items.filters.help") };
        }
        return pointed;
    }

    /**
     * A section's heading at the cursor: a folding heading with its count where the list has more than one section, a
     * press folding or opening the section, and a plain heading where it has one.
     */
    std::optional<ui::PointedRow> ItemBrowserView::drawSectionHeading(const std::size_t section, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const auto& at = _sections[section];
        const auto pos = ImGui::GetCursorScreenPos();
        if (_sections.size() == 1) {
            controls::sectionHeading(at.name, pos.x + width, {}, look().controlHeight);
            return pointed;
        }
        auto& foldedKeys = folds();
        bool folded = foldedKeys.contains(at.key);
        ImGui::PushID(at.key.c_str());
        const auto row = controls::addFoldingRow("##section", folded);
        ImGui::PopID();
        if (row.pressed) {
            controls::get().pulse();
            if (folded) {
                foldedKeys.insert(at.key);
            } else {
                foldedKeys.erase(at.key);
            }
        }
        if (row.shown) {
            const std::array counts{ controls::MarkedCount{ .mark = controls::CountMark::None, .text = std::to_string(at.items.size()), .color = colors().muted } };
            controls::drawFoldingHeading(at.name, pos, width, folded, counts);
            controls::targets().add(controls::target::ROW, "section:" + at.key, ImRect(pos, ImVec2(pos.x + width, pos.y + look().controlHeight)));
        }
        if (row.pointed) {
            pointed = ui::PointedRow{ .text = at.name, .help = g_strings.format(folded ? "items.section.helpFolded" : "items.section.help", at.items.size()) };
        }
        return pointed;
    }

    /**
     * The list of the items, in a scrolling pane of its own under the filters, by section: each section's heading, a
     * row high and right above its first item, then its items a row and a gap apart, the items of a folded section
     * left out. Only the lines in sight are drawn, by their places, as the clipper does for rows of one height; the row
     * whose exact amount is typed is drawn wherever it is, as its text input needs. With no item it says why: the
     * search found none here, or the source has none of the type. A change of what it lists starts it at its top.
     */
    std::optional<ui::PointedRow> ItemBrowserView::drawItems(const ItemIndex& index, const ImVec2& pos, const float width, const float height)
    {
        std::optional<ui::PointedRow> pointed;
        ImGui::SetCursorScreenPos(pos);
        if (ImGui::BeginChild("ItemRows", ImVec2(width, height), ImGuiChildFlags_None, ImGuiWindowFlags_None)) {
            if (std::exchange(_scrollToTop, false)) {
                ImGui::SetScrollY(0.0f);
            }
            if (_shown.empty()) {
                drawMuted(_query.empty() ? g_strings.get("items.nothingHere") : g_strings.get("items.nothingMatches"), controls::rowWidth());
            } else {
                const float rowWidth = controls::rowWidth();
                const float base = ImGui::GetCursorPosY();
                const float top = ImGui::GetScrollY() - base;
                const float bottom = top + ImGui::GetWindowHeight();
                const bool folding = _sections.size() > 1;
                float y = 0.0f;
                const auto inSight = [&](const float lineTop) {
                    return lineTop + look().controlHeight >= top && lineTop <= bottom;
                };
                for (std::size_t section = 0; section < _sections.size(); ++section) {
                    if (inSight(y)) {
                        ImGui::SetCursorPosY(base + y);
                        if (auto headingPointed = drawSectionHeading(section, rowWidth)) {
                            pointed = std::move(headingPointed);
                        }
                    }
                    y += look().controlHeight;
                    if (folding && folds().contains(_sections[section].key)) {
                        continue;
                    }
                    for (const auto item : _sections[section].items) {
                        if (inSight(y) || (_typedItem == item && _typedSection == section)) {
                            ImGui::SetCursorPosY(base + y);
                            if (auto rowPointed = drawItem(index, section, item)) {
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
     * An item's row: its name, and the amount control, a slider over the stops with Add in its value's place. A press on
     * Add adds the amount; a long press on it types an exact amount instead, the button a field until Done, which adds
     * it, or Back, which gives the button back. The help line has the plugin and how many the player has.
     */
    std::optional<ui::PointedRow> ItemBrowserView::drawItem(const ItemIndex& index, const std::size_t section, const std::size_t item)
    {
        std::optional<ui::PointedRow> pointed;
        const auto& entry = index.entries()[item];
        // an item in two sections is two rows
        ImGui::PushID(static_cast<int>(section));
        ImGui::PushID(static_cast<int>(item));
        const auto pos = ImGui::GetCursorScreenPos();
        const float rowRight = pos.x + controls::rowWidth();
        const float right = rowRight - slotWidth();
        const auto& io = ImGui::GetIO();
        const auto row = controls::addRow(true);
        const controls::SliderLayout layout;
        const auto button = controls::controlBox(right - layout.valueWidth, pos.y, layout.valueWidth);
        const bool onButton = row.pointed && button.Contains(io.MousePos);
        const auto star = ui::slotBox(rowRight, pos.y);
        const bool onStar = row.pointed && star.Contains(io.MousePos);
        if (row.started) {
            _pressedItem = onButton ? std::optional(item) : std::nullopt;
            _longPressed = false;
        }
        const bool pressingAdd = row.held && _pressedItem == item;

        // the slider, which a press on Add is not for
        const controls::SliderRow sliderRow{ .pointed = row.pointed, .started = row.started && !onButton, .held = row.held && _pressedItem != item };
        const auto amountId = ImGui::GetID("amount");
        const auto kept = _amounts.find(item);
        const auto stop = kept == _amounts.end() ? std::size_t{ 0 } : kept->second;
        const controls::SliderRange range{ .min = 0.0f, .max = static_cast<float>(AMOUNT_STOPS.size() - 1), .step = 1.0f };
        const auto edit = controls::sliderEdit(amountId, right, pos.y, sliderRow, static_cast<float>(stop), range, layout);
        const auto shownStop = std::clamp<std::size_t>(static_cast<std::size_t>(std::lround(edit.value)), 0, AMOUNT_STOPS.size() - 1);
        if (edit.write) {
            _amounts[item] = shownStop;
        }
        if (edit.pulse) {
            controls::get().pulse();
        }
        const int amount = AMOUNT_STOPS[shownStop];

        // a long press on Add types an exact amount; letting go of a short one adds the slider's
        const auto typedId = ImGui::GetID("exact");
        bool startTyping = false;
        if (pressingAdd && onButton && !_longPressed && io.MouseDownDuration[ImGuiMouseButton_Left] >= LONG_PRESS_SECONDS) {
            _longPressed = true;
            startTyping = true;
            _typedSection = section;
            _typedItem = item;
            _typedId = typedId;
            controls::get().pulse();
        }
        if (row.pressed && _pressedItem == item && onButton && !_longPressed) {
            add(index, item, amount);
        }
        bool typing = false;
        if (_typedItem == item && _typedSection == section) {
            const auto typed = controls::textEdit(typedId, button, startTyping, "", { .chars = controls::TextChars::Integer, .maxLength = EXACT_MAX_LENGTH });
            typing = startTyping || controls::get().isTextEdited(typedId);
            if (typed.write) {
                _typedItem.reset();
                _typedSection.reset();
                int exact = 0;
                const auto& text = *typed.write;
                if (std::from_chars(text.data(), text.data() + text.size(), exact).ec == std::errc() && exact > 0) {
                    add(index, item, exact);
                }
            } else if (!typing) {
                _typedItem.reset();
                _typedSection.reset();
            }
        }

        if (_resultItem == item) {
            if (row.pointed) {
                _resultPointed = true;
            } else if (_resultPointed) {
                _resultRead = true;
            }
        }
        if (row.shown) {
            const float sliderLeft = controls::drawSlider(amountId, right, pos.y, sliderRow, edit.value, range, controls::Tone::Normal, {}, layout);
            if (!typing) {
                controls::drawButtonFrame(button, onButton, pressingAdd);
                const auto text = g_strings.format("items.add.button", amount);
                const float fontSize = controls::textWidth(text) + look().space2 * 2.0f > button.GetWidth() ? look().detailFontSize : look().bodyFontSize;
                ImGui::PushFont(nullptr, fontSize);
                const float textWidth = controls::textWidth(text);
                const float textLeft = button.Min.x + std::max(0.0f, (button.GetWidth() - textWidth) * 0.5f);
                controls::drawText(textLeft, button.Max.x, button.Min.y, button.GetHeight(), controls::get().tone(controls::Tone::Normal).color, text);
                ImGui::PopFont();
            }
            const auto mark = _resultItem == item ? resultMark(_result.status, _resultRead) : controls::Mark::None;
            const auto found = foundIn(_query, index.name(item));
            controls::drawRowLabel(pos, sliderLeft - look().space3, index.name(item), mark, found);
            ui::drawFavoriteStar(star, onStar);
            controls::targets().add(controls::target::ROW, itemKey(index, entry), ImRect(pos, ImVec2(rowRight, pos.y + look().controlHeight)));
        }
        if (onStar) {
            pointed = ui::favoritePointed();
        } else if (row.pointed) {
            const int have = _host.inventoryCount(entry.formId);
            const auto haveText = have > 0 ? g_strings.format("items.row.have", have) : g_strings.get("items.row.none");
            auto help = g_strings.format("items.row.help", haveText, index.plugins()[entry.plugin].name);
            if (index.options().collapseSameNames) {
                if (const auto same = index.sameNameCount(item, _source, _filter); same > 1) {
                    help += " " + g_strings.format("items.row.sameName", same - 1);
                }
            }
            ui::PointedRow pointedRow{ .text = std::string(index.name(item)), .help = std::move(help) };
            if (_resultItem == item) {
                pointedRow.result = _result.message;
                pointedRow.status = _result.status;
            }
            pointed = std::move(pointedRow);
        }
        ImGui::PopID();
        ImGui::PopID();
        return pointed;
    }

    /**
     * Adds an amount of an item through the host, as a press does, and keeps the result with its row.
     */
    void ItemBrowserView::add(const ItemIndex& index, const std::size_t item, const int count)
    {
        const auto& entry = index.entries()[item];
        _result = _host.add({ .plugin = index.plugins()[entry.plugin].name, .localId = index.localId(entry) }, count);
        _resultItem = item;
        _resultPointed = false;
        _resultRead = false;
    }

    /**
     * A text in the muted color, wrapped to the width, as an empty list's line.
     */
    void ItemBrowserView::drawMuted(const std::string& text, const float width) const
    {
        const std::array pieces{ controls::TextPiece{ .text = text, .color = colors().muted } };
        const auto pos = ImGui::GetCursorScreenPos();
        const float height =
            controls::drawWrappedText(pieces, controls::TextAlign::Left, ImVec2(pos.x + controls::headingTextInset(), pos.y), width - controls::headingTextInset());
        ImGui::Dummy(ImVec2(width, height));
    }
}
