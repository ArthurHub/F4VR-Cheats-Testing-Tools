#include "Rows.h"

#include <cmath>
#include <functional>
#include <string>

#include <imgui_internal.h>

#include "imgui/controls/Buttons.h"
#include "imgui/controls/Frames.h"
#include "imgui/controls/Icons.h"
#include "imgui/controls/Labelled.h"
#include "imgui/controls/Marks.h"
#include "imgui/controls/Targets.h"
#include "imgui/controls/Text.h"
#include "strings/Strings.h"

namespace cheat_tools_vr::ui
{
    namespace
    {
        /**
         * A row of the panel at the cursor, as the framework's labelled rows are: the whole row is pressed, its label
         * is drawn up to its control, with the amber dot after it while changed, and it is a `row` target by its id.
         * `drawControl` draws the control at the row's right, pointed and held as the row is, and returns its left edge. The row stays the last item,
         * so `ImGui::IsItemHovered()` tells the ray is on it.
         */
        controls::Row panelRow(const std::string_view id, const std::string_view label, const RowLook& look,
            const std::function<float(const ImVec2& pos, float right, const controls::Row& row)>& drawControl)
        {
            ImGui::PushID(id.data(), id.data() + id.size());
            const auto pos = ImGui::GetCursorScreenPos();
            const float right = pos.x + controls::rowWidth();
            auto row = controls::addRow(!look.disabled);
            const auto item = ImGui::GetCurrentContext()->LastItemData;
            if (row.pressed) {
                controls::get().pulse();
            }
            ImGui::BeginDisabled(look.disabled);
            if (row.shown) {
                const float controlLeft = drawControl(pos, right, row);
                const float labelWidth = controls::drawRowLabel(pos,
                    controlLeft - ui::look().space3 - (look.dot ? controls::DOT_WIDTH + ui::look().space2 : 0.0f),
                    label,
                    controls::Mark::None,
                    look.found);
                if (look.dot) {
                    const float dotLeft = pos.x + controls::headingTextInset() + labelWidth + ui::look().space2;
                    controls::drawDot(ImVec2(dotLeft + controls::DOT_WIDTH * 0.5f, pos.y + ui::look().controlHeight * 0.5f), colors().warning);
                }
                controls::targets().add(controls::target::ROW, id, ImRect(pos, ImVec2(right, pos.y + ui::look().controlHeight)));
            }
            ImGui::EndDisabled();
            ImGui::GetCurrentContext()->LastItemData = item;
            ImGui::PopID();
            return row;
        }
    }

    /**
     * A row that runs an action: its label, and a button at its right named by the action's verb. A press anywhere on
     * the row presses the button.
     */
    controls::Row buttonRow(const std::string_view id, const std::string_view label, const std::string_view buttonText, const RowLook& look)
    {
        return panelRow(id, label, look, [&](const ImVec2& pos, const float right, const controls::Row& row) {
            const float width = std::ceil(controls::textWidth(buttonText) + ui::look().space4 * 2.0f);
            const auto box = controls::controlBox(right - width, pos.y, width);
            controls::drawButtonFrame(box, row.pointed, row.held);
            controls::drawText(box.Min.x + ui::look().space4, box.Max.x - ui::look().space4, box.Min.y, box.GetHeight(), controls::get().tone(look.tone).color, buttonText);
            return box.Min.x;
        });
    }

    /**
     * A row of a switch: its label, and the off and on switcher at its right showing `on`. A press anywhere on the row
     * is the caller's to flip it.
     */
    controls::Row switchRow(const std::string_view id, const std::string_view label, const bool on, const RowLook& look)
    {
        const auto offText = strings::g_strings.get("row.off");
        const auto onText = strings::g_strings.get("row.on");
        return panelRow(id, label, look, [&](const ImVec2& pos, const float right, const controls::Row&) {
            return controls::drawSwitcher(right, pos.y, on, look.tone, offText.c_str(), onText.c_str());
        });
    }

    /**
     * The room at a row's right for its slot, as the design's control column has it: the gap before it and a control's
     * height. It holds Reset or the favorite star, and is kept where a row has neither, so the controls line up.
     */
    float slotWidth()
    {
        return ui::look().controlHeight + ui::look().space2;
    }

    /**
     * The slot's box at a row's right edge, a control's height square.
     */
    ImRect slotBox(const float rowRight, const float top)
    {
        return controls::controlBox(rowRight - ui::look().controlHeight, top, ui::look().controlHeight);
    }

    /**
     * The favorite star in a slot, in a button's frame: its outline muted, in the accent under the ray. It only draws:
     * Favorites come with milestone 8, so a press does nothing yet.
     */
    void drawFavoriteStar(const ImRect& box, const bool pointed)
    {
        controls::drawButtonFrame(box, pointed, false);
        controls::drawIcon(controls::Icon::Star, box.GetCenter(), pointed ? colors().accent : colors().muted);
    }

    /**
     * What the help line says while the ray is on a favorite star.
     */
    PointedRow favoritePointed()
    {
        return { .text = strings::g_strings.get("row.favorite"), .help = strings::g_strings.get("row.favorite.help") };
    }
}
