#include "ActionRows.h"

#include <algorithm>
#include <cmath>

#include <imgui_internal.h>

#include "Drawing.h"
#include "Rows.h"
#include "imgui/controls/Choices.h"
#include "imgui/controls/Frames.h"
#include "imgui/controls/Labelled.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Sliders.h"
#include "imgui/controls/Targets.h"
#include "imgui/controls/Text.h"

namespace cheats_tools::ui
{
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
     * An action row at a place, as the design system's ActionRow: its name, and at its right before the favorite
     * star's slot either the amount control, a slider over the stops with the button in its value's place, or with no
     * stops the button alone in the value box's place. The button's text says the amount, too wide for its box in the
     * detail size. A press on the button gives the amount to run with; the star only draws. `stop` is the slider's place
     * among the stops, which a move writes. Disabled, it draws dimmed and runs nothing.
     */
    ActionRowDrawn drawActionRow(const ImVec2& pos, const float width, const ActionRowSpec& spec, std::size_t& stop)
    {
        ActionRowDrawn drawn;
        ImGui::SetCursorScreenPos(pos);
        ImGui::PushID(spec.key.data(), spec.key.data() + spec.key.size());
        const float rowRight = pos.x + width;
        const float right = rowRight - slotWidth();
        const auto& io = ImGui::GetIO();
        ImGui::BeginDisabled(!spec.enabled);
        const auto row = controls::addRow(spec.enabled);
        drawn.hovered = ImGui::IsMouseHoveringRect(pos, ImVec2(rowRight, pos.y + look().controlHeight)) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
        const controls::SliderLayout layout;
        const auto button = controls::controlBox(right - layout.valueWidth, pos.y, layout.valueWidth);
        const bool onButton = row.pointed && button.Contains(io.MousePos);
        const bool heldOnButton = row.held && button.Contains(io.MouseClickedPos[0]);
        const auto star = slotBox(rowRight, pos.y);
        drawn.onStar = drawn.hovered && star.Contains(io.MousePos);

        const bool hasSlider = spec.stops.size() > 1;
        int amount = spec.stops.empty() ? 1 : spec.stops[std::min(stop, spec.stops.size() - 1)];
        const controls::SliderRow sliderRow{ .pointed = row.pointed, .started = row.started && !onButton, .held = row.held && !button.Contains(io.MouseClickedPos[0]) };
        const auto amountId = ImGui::GetID("amount");
        const controls::SliderRange range{ .min = 0.0f, .max = static_cast<float>(hasSlider ? spec.stops.size() - 1 : 0), .step = 1.0f };
        float sliderValue = static_cast<float>(stop);
        if (hasSlider) {
            const auto edit = controls::sliderEdit(amountId, right, pos.y, sliderRow, sliderValue, range, layout);
            sliderValue = edit.value;
            const auto shownStop = std::clamp<std::size_t>(static_cast<std::size_t>(std::lround(edit.value)), 0, spec.stops.size() - 1);
            if (edit.write) {
                stop = shownStop;
            }
            if (edit.pulse) {
                controls::get().pulse();
            }
            amount = spec.stops[shownStop];
        }
        if (row.pressed && onButton && button.Contains(io.MouseClickedPos[0]) && spec.enabled) {
            drawn.pressed = amount;
        }

        if (row.shown) {
            const float controlLeft = hasSlider ? controls::drawSlider(amountId, right, pos.y, sliderRow, sliderValue, range, controls::Tone::Normal, {}, layout) : button.Min.x;
            controls::drawButtonFrame(button, onButton, heldOnButton);
            const auto text = spec.buttonText(amount);
            const float fontSize = controls::textWidth(text) + look().space2 * 2.0f > button.GetWidth() ? look().detailFontSize : look().bodyFontSize;
            ImGui::PushFont(nullptr, fontSize);
            const float textWidth = controls::textWidth(text);
            const float textLeft = button.Min.x + std::max(0.0f, (button.GetWidth() - textWidth) * 0.5f);
            controls::drawText(textLeft, button.Max.x, button.Min.y, button.GetHeight(), controls::get().tone(controls::Tone::Normal).color, text);
            ImGui::PopFont();
            controls::drawRowLabel(pos, controlLeft - look().space3, spec.label, spec.mark, spec.found);
            drawFavoriteStar(star, drawn.onStar);
            controls::targets().add(controls::target::ROW, spec.key, ImRect(pos, ImVec2(rowRight, pos.y + look().controlHeight)));
        }
        ImGui::EndDisabled();
        ImGui::PopID();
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
