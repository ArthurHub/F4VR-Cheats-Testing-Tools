#include "ActionRows.h"

#include <algorithm>
#include <array>
#include <charconv>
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
#include "imgui/controls/TextInputs.h"

namespace
{
    // the row whose button a press started on, and whether its long press opened the keyboard, so letting go runs
    // nothing; one press is held at a time
    ImGuiID g_pressedButton = 0;
    bool g_longPressed = false;
}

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
     * An action row at a place, as the design system's ActionRow: its name with the amber dot after it while changed,
     * and at its right before its slot either the amount control, a slider over the stops with the button in its
     * value's place, or with no stops the button alone in the value box's place, a press anywhere on the row pressing
     * it. The button's text says the amount, too wide for its box in the detail size, in the row's tone. A press on the
     * button gives the amount to run with; with `exactAmount`, a long press on it types an exact amount instead, the
     * button a field until Done, which gives the typed amount, or Back. The slot holds the favorite star, which only
     * draws, or stays empty so the controls line up. `stop` is the slider's place among the stops, which a move writes.
     * Disabled, it draws dimmed and runs nothing.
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
        const auto item = ImGui::GetCurrentContext()->LastItemData;
        drawn.hovered = ImGui::IsMouseHoveringRect(pos, ImVec2(rowRight, pos.y + look().controlHeight)) && ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
        const controls::SliderLayout layout;
        const auto button = controls::controlBox(right - layout.valueWidth, pos.y, layout.valueWidth);
        const auto star = slotBox(rowRight, pos.y);
        drawn.onStar = spec.star && drawn.hovered && star.Contains(io.MousePos);
        const bool hasSlider = spec.stops.size() > 1;
        // a row with a slider is pressed on its button; a plain one anywhere but on its star
        const bool onButton = row.pointed && (hasSlider ? button.Contains(io.MousePos) : !drawn.onStar);
        const bool startedOnButton = hasSlider ? button.Contains(io.MouseClickedPos[0]) : !(spec.star && star.Contains(io.MouseClickedPos[0]));
        const auto id = ImGui::GetID("row");
        if (row.started) {
            g_pressedButton = startedOnButton ? id : 0;
            g_longPressed = false;
        }
        const bool pressingButton = row.held && g_pressedButton == id;

        int amount = spec.stops.empty() ? 1 : spec.stops[std::min(stop, spec.stops.size() - 1)];
        const controls::SliderRow sliderRow{ .pointed = row.pointed, .started = row.started && !startedOnButton, .held = row.held && g_pressedButton != id };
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

        // a long press on the button types an exact amount; letting go of a short one runs the shown amount
        const auto typedId = ImGui::GetID("exact");
        bool startTyping = false;
        if (spec.exactAmount && pressingButton && onButton && !g_longPressed && io.MouseDownDuration[ImGuiMouseButton_Left] >= LONG_PRESS_SECONDS) {
            g_longPressed = true;
            startTyping = true;
            controls::get().pulse();
        }
        if (row.pressed && g_pressedButton == id && onButton && !g_longPressed && spec.enabled) {
            if (!hasSlider) {
                controls::get().pulse();
            }
            drawn.pressed = amount;
        }
        if (startTyping || controls::get().isTextEdited(typedId)) {
            const auto typed = controls::textEdit(typedId, button, startTyping, "", { .chars = controls::TextChars::Integer, .maxLength = EXACT_MAX_LENGTH });
            drawn.typing = startTyping || controls::get().isTextEdited(typedId);
            int exact = 0;
            if (typed.write && std::from_chars(typed.write->data(), typed.write->data() + typed.write->size(), exact).ec == std::errc() && exact > 0) {
                drawn.pressed = exact;
                drawn.typing = false;
            }
        }

        if (row.shown) {
            const float controlLeft = hasSlider ? controls::drawSlider(amountId, right, pos.y, sliderRow, sliderValue, range, controls::Tone::Normal, {}, layout) : button.Min.x;
            if (!drawn.typing) {
                controls::drawButtonFrame(button, onButton, pressingButton && onButton);
                const auto text = spec.buttonText(amount);
                const float fontSize = controls::textWidth(text) + look().space2 * 2.0f > button.GetWidth() ? look().detailFontSize : look().bodyFontSize;
                ImGui::PushFont(nullptr, fontSize);
                const float textWidth = controls::textWidth(text);
                const float textLeft = button.Min.x + std::max(0.0f, (button.GetWidth() - textWidth) * 0.5f);
                controls::drawText(textLeft, button.Max.x, button.Min.y, button.GetHeight(), controls::get().tone(spec.tone).color, text);
                ImGui::PopFont();
            }
            const float labelRight = controlLeft - look().space3 - (spec.dot ? controls::DOT_WIDTH + look().space2 : 0.0f);
            const float labelWidth = controls::drawRowLabel(pos, labelRight, spec.label, spec.mark, spec.found);
            if (spec.dot) {
                const float dotLeft = pos.x + controls::headingTextInset() + labelWidth + look().space2;
                controls::drawDot(ImVec2(dotLeft + controls::DOT_WIDTH * 0.5f, pos.y + look().controlHeight * 0.5f), colors().warning);
            }
            if (spec.star) {
                drawFavoriteStar(star, drawn.onStar);
            }
            controls::targets().add(controls::target::ROW, spec.key, ImRect(pos, ImVec2(rowRight, pos.y + look().controlHeight)));
        }
        ImGui::EndDisabled();
        // the row stays the last item, so ImGui::IsItemHovered() tells the ray is on it
        ImGui::GetCurrentContext()->LastItemData = item;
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
