#include "ActionRows.h"

#include <algorithm>
#include <array>
#include <cmath>

#include <imgui_internal.h>

#include "Drawing.h"
#include "Rows.h"
#include "imgui/controls/Choices.h"
#include "imgui/controls/Frames.h"
#include "imgui/controls/Labelled.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Targets.h"
#include "imgui/controls/Text.h"

namespace cheats_tools::ui
{
    /**
     * Where a query matched a name, as the framework's controls underline it. None without a query.
     */
    std::vector<controls::TextRange> foundIn(const search::SearchQuery& query, const std::string_view name)
    {
        std::vector<controls::TextRange> ranges;
        if (!query.empty()) {
            for (const auto& range : search::matchRanges(query, name)) {
                ranges.push_back({ .begin = range.begin, .end = range.end });
            }
        }
        return ranges;
    }

    /**
     * A text in the muted color at the cursor, wrapped to the width and set in as a row's text is, as a page's help
     * or an empty list's line.
     */
    void drawMutedText(const std::string& text, const float width)
    {
        const std::array pieces{ controls::TextPiece{ .text = text, .color = colors().muted } };
        const auto pos = ImGui::GetCursorScreenPos();
        const float height =
            controls::drawWrappedText(pieces, controls::TextAlign::Left, ImVec2(pos.x + controls::headingTextInset(), pos.y), width - controls::headingTextInset());
        ImGui::Dummy(ImVec2(width, height));
    }

    /**
     * The mark after a row's name for its last result: the info mark until it is read, the hollow triangle for a
     * refusal and the filled one for a failure, which stay.
     */
    controls::Mark resultMark(const actions::ResultStatus status, const bool read)
    {
        switch (status) {
        case actions::ResultStatus::Done:
            return read ? controls::Mark::None : controls::Mark::Info;
        case actions::ResultStatus::Refused:
            return controls::Mark::Warning;
        default:
            return controls::Mark::Error;
        }
    }

    /**
     * Keeps a new result, unread.
     */
    void RowResult::set(actions::ActionResult value)
    {
        result = std::move(value);
        pointed = false;
        read = false;
    }

    /**
     * Follows the ray over the row each frame: a result is read once the ray was on the row and left it.
     */
    void RowResult::follow(const bool hovered)
    {
        if (!result) {
            return;
        }
        if (hovered) {
            pointed = true;
        } else if (pointed) {
            read = true;
        }
    }

    controls::Mark RowResult::mark() const
    {
        return result ? resultMark(result->status, read) : controls::Mark::None;
    }

    /**
     * Puts the result's text and status in what the help line tells of the row.
     */
    void RowResult::tell(PointedRow& row) const
    {
        if (result) {
            row.result = result->message;
            row.status = result->status;
        }
    }

    /**
     * An action row at a place, as the design system's ActionRow: the framework's `labelledAction` (the amount control
     * or a plain button in the value box's place, a long press typing an exact amount where asked, the amber dot while
     * changed) with the favorite star in its slot, which only draws, or the slot left empty so the controls line up.
     * `stop` is the slider's place among the stops. Disabled, it draws dimmed and runs nothing, and the help line still
     * tells it.
     */
    ActionRowDrawn drawActionRow(const ImVec2& pos, const ActionRowSpec& spec, std::size_t& stop)
    {
        ActionRowDrawn drawn;
        ImGui::SetCursorScreenPos(pos);
        const auto pressed = controls::labelledAction(spec.label,
            stop,
            { .stops = spec.stops, .buttonText = spec.buttonText, .exact = spec.exactAmount },
            { .mark = spec.mark, .tone = spec.tone, .disabled = !spec.enabled, .found = spec.found, .dot = spec.dot, .slot = slotWidth(), .key = spec.key });
        drawn.hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
        drawn.pressed = pressed.amount;
        drawn.typing = pressed.typing;
        if (spec.star) {
            const auto star = slotBox(pos.x + controls::rowWidth(), pos.y);
            drawn.onStar = drawn.hovered && star.Contains(ImGui::GetIO().MousePos);
            drawFavoriteStar(star, drawn.onStar);
        }
        return drawn;
    }

    /**
     * A row of a choice: its name, and a dropdown in the control column with the chosen option's name, without the
     * leading spaces of an indented one, and its count. Its list has the options of the places given, each with its
     * count, a lead before it where it has one, and a rule after the option given. A press on the row opens the list.
     */
    ChoiceDrawn drawChoiceRow(const char* key, const ImVec2& pos, const float width, const std::size_t chosen, const ChoiceOptions& options, const std::string& label,
        const std::string& help)
    {
        ChoiceDrawn drawn;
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
        if (row.shown) {
            controls::drawRowLabel(pos, box.Min.x - look().space3, label);
            std::string chosenName = chosen < options.names.size() ? options.names[chosen] : std::string();
            chosenName.erase(0, chosenName.find_first_not_of(' '));
            controls::drawDropdown(box,
                chosenName,
                {},
                controls::Tone::Normal,
                ImGui::IsPopupOpen(listId, ImGuiPopupFlags_None),
                chosen < options.counts.size() ? options.counts[chosen] : std::string());
            controls::targets().add(controls::target::ROW, key, ImRect(pos, ImVec2(right, pos.y + look().controlHeight)));
        }
        if (row.pointed) {
            drawn.pointed = PointedRow{ .text = label, .help = help };
        }

        std::vector<std::string_view> texts;
        std::vector<std::string_view> details;
        std::vector<std::string_view> leadTexts;
        std::optional<std::size_t> chosenOption;
        for (const auto place : options.places) {
            if (place == chosen) {
                chosenOption = texts.size();
            }
            texts.emplace_back(options.names[place]);
            details.emplace_back(place < options.counts.size() ? options.counts[place] : std::string_view());
            if (!options.leads.empty()) {
                leadTexts.emplace_back(place < options.leads.size() ? options.leads[place] : std::string_view());
            }
        }
        const auto list = controls::drawList(listId, box, texts, chosenOption, {}, { .details = details, .leads = leadTexts, .ruleAfter = options.ruleAfter });
        if (list.pointed && *list.pointed < options.places.size()) {
            drawn.pointed = PointedRow{ .text = label, .help = std::string(texts[*list.pointed]) };
        }
        if (list.picked && *list.picked < options.places.size() && options.places[*list.picked] != chosen) {
            drawn.picked = options.places[*list.picked];
        }
        ImGui::PopID();
        return drawn;
    }
}
