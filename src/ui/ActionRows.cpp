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
}
