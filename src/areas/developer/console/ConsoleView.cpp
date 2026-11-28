#include "ConsoleView.h"

#include <imgui_internal.h>

#include "ConsoleCommands.h"
#include "imgui/controls/Buttons.h"
#include "imgui/controls/Choices.h"
#include "imgui/controls/Frames.h"
#include "imgui/controls/Marks.h"
#include "imgui/controls/Targets.h"
#include "imgui/controls/Text.h"
#include "imgui/controls/TextInputs.h"
#include "strings/Strings.h"
#include "ui/Drawing.h"

using cheat_tools_vr::strings::g_strings;

namespace
{
    namespace controls = f4cf::imgui::controls;
    using cheat_tools_vr::ui::colors;
    using cheat_tools_vr::ui::look;

    // the lines the output keeps, as many as the console's ring
    constexpr std::size_t KEPT_LINES = f4cf::f4vr::ConsoleLines::DEFAULT_CAPACITY;

    // the command line's text input, by its id in the content pane
    constexpr auto COMMAND_ID = "##consoleCommand";

    // the most characters a command takes
    constexpr int COMMAND_MAX_LENGTH = 256;

    /**
     * A button's box at the left given, as wide as its label needs, on a control's line.
     */
    ImRect buttonBox(const float left, const float top, const std::string& label)
    {
        const float width = std::max(controls::textWidth(label) + look().space3 * 2.0f, look().controlHeight * 2.0f);
        return { ImVec2(left, top), ImVec2(left + width, top + look().controlHeight) };
    }

    /**
     * An arrow, up or down, the controls' arrow turned, in a box of their ARROW_SIZE centred at the point given. The
     * controls have no up arrow, and draw theirs in the accent only.
     */
    void drawVerticalArrow(const ImVec2& center, const bool up, const ImU32 color)
    {
        const ImVec2 at(center.x - controls::ARROW_SIZE * 0.5f, center.y - controls::ARROW_SIZE * 0.5f);
        if (up) {
            ImGui::GetWindowDrawList()->AddTriangleFilled(ImVec2(at.x + 2.0f, at.y + 10.0f), ImVec2(at.x + 7.0f, at.y + 3.0f), ImVec2(at.x + 12.0f, at.y + 10.0f), color);
        } else {
            ImGui::GetWindowDrawList()->AddTriangleFilled(ImVec2(at.x + 2.0f, at.y + 4.0f), ImVec2(at.x + 12.0f, at.y + 4.0f), ImVec2(at.x + 7.0f, at.y + 11.0f), color);
        }
    }

    /**
     * A square button with an arrow up or down, in a step button's frame, disabled where it has nothing to do, its target
     * a button by its name. Returns whether it was pressed, and says whether the ray is on it.
     */
    bool arrowButton(const char* id, const ImRect& box, const bool up, const bool enabled, const std::string& name, bool& hovered)
    {
        ImGui::SetCursorScreenPos(box.Min);
        ImGui::BeginDisabled(!enabled);
        const bool pressed = ImGui::InvisibleButton(id, box.GetSize());
        ImGui::EndDisabled();
        hovered = ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled);
        controls::drawButtonFrame(box, hovered && enabled, ImGui::IsItemActive());
        drawVerticalArrow(box.GetCenter(), up, enabled ? colors().accent : colors().muted);
        controls::targets().add(controls::target::BUTTON, name, box);
        if (pressed) {
            controls::get().pulse();
        }
        return pressed;
    }
}

namespace cheat_tools_vr::areas::developer::console
{
    /**
     * The view of the game, and its history read from its file.
     */
    ConsoleView::ConsoleView(ConsoleViewHost host)
        : _host(std::move(host))
    {
        if (!_host.historyFile.empty()) {
            _history.load(_host.historyFile);
        }
    }

    /**
     * The shortcuts, the output and the command line, top to bottom in the height given. Starts the console's capture
     * as it is first drawn, and says once, in the output, when it could not.
     */
    std::optional<ui::PointedRow> ConsoleView::draw(const float width, const float height)
    {
        if (!_host.startCapture() && !_captureFailedShown) {
            _captureFailedShown = true;
            _lines.push_back({ .text = g_strings.get("console.notCaptured"), .error = true });
        }
        takeNewLines();

        const auto pos = ImGui::GetCursorScreenPos();
        const float gap = look().space2;
        const float rowHeight = look().controlHeight;
        const float outputTop = pos.y + rowHeight + gap;
        const float outputHeight = std::max(rowHeight, height - rowHeight * 2.0f - gap * 2.0f);

        // the output first, so the shortcuts' list opens over it
        std::optional<ui::PointedRow> pointed = drawOutput(ImVec2(pos.x, outputTop), width, outputHeight);
        if (auto command = drawCommandLine(ImVec2(pos.x, outputTop + outputHeight + gap), width)) {
            pointed = std::move(command);
        }
        if (auto shortcuts = drawShortcuts(pos, width)) {
            pointed = std::move(shortcuts);
        }
        ImGui::SetCursorScreenPos(pos);
        ImGui::Dummy(ImVec2(width, rowHeight + gap + outputHeight + gap + rowHeight));
        return pointed;
    }

    /**
     * The shortcuts' list at the top: a press reads the shortcut file again and opens the list of their names; the help
     * line tells the commands of the one the ray is on. Picking one runs it at once, and the box shows "Run a shortcut" again. A file
     * that cannot be read is a line in the error color, and the list keeps the shortcuts read before.
     */
    std::optional<ui::PointedRow> ConsoleView::drawShortcuts(const ImVec2& pos, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const ImRect box(pos, ImVec2(pos.x + width, pos.y + look().controlHeight));
        const auto listId = ImGui::GetID("##shortcuts");

        ImGui::SetCursorScreenPos(box.Min);
        const bool pressed = ImGui::InvisibleButton("##shortcutsBox", box.GetSize());
        if (ImGui::IsItemHovered()) {
            pointed = ui::PointedRow{ .text = g_strings.get("console.shortcuts"), .help = g_strings.get("console.shortcuts.help") };
        }
        controls::targets().add(controls::target::ROW, "console.shortcuts", box);
        if (pressed) {
            controls::get().pulse();
            if (!_host.shortcutsFile.empty()) {
                auto read = readShortcuts(_host.shortcutsFile);
                if (read.error.empty()) {
                    _shortcuts = std::move(read.shortcuts);
                } else {
                    _lines.push_back({ .text = g_strings.format("console.shortcuts.notRead", read.error), .error = true });
                }
            }
            _shortcutNames.clear();
            _shortcutCommands.clear();
            for (const auto& shortcut : _shortcuts) {
                _shortcutNames.push_back(shortcut.name);
                std::string commands;
                for (const auto& command : shortcut.commands) {
                    commands += commands.empty() ? command : "; " + command;
                }
                _shortcutCommands.push_back(std::move(commands));
            }
            ImGui::OpenPopupEx(listId);
        }

        controls::drawDropdown(box, g_strings.get("console.shortcuts.placeholder"), {}, controls::Tone::Normal, controls::get().isListOpen());
        std::vector<std::string_view> names(_shortcutNames.begin(), _shortcutNames.end());
        const auto drawn = controls::drawList(listId, box, names, std::nullopt);
        if (drawn.pointed && *drawn.pointed < _shortcuts.size()) {
            pointed = ui::PointedRow{ .text = _shortcuts[*drawn.pointed].name, .help = g_strings.format("console.shortcut.help", _shortcutCommands[*drawn.pointed]) };
        }
        if (drawn.picked && *drawn.picked < _shortcuts.size()) {
            std::string lines;
            for (const auto& command : _shortcuts[*drawn.picked].commands) {
                lines += lines.empty() ? command : "\n" + command;
            }
            runCommand(lines);
        }
        return pointed;
    }

    /**
     * Sets the command line's text, as typed, and ends its edit; for devbench and the tests, which type no keys.
     */
    void ConsoleView::setCommandLine(std::string text)
    {
        _commandLine = std::move(text);
        if (_commandId != 0 && controls::get().isTextEdited(_commandId)) {
            controls::get().endTextEdit();
        }
    }

    /**
     * Runs the command line, keeps it in the history and its file, and empties the line.
     */
    void ConsoleView::runCommandLine()
    {
        const auto command = _commandLine;
        runCommand(command);
        _history.add(command);
        if (!_host.historyFile.empty()) {
            _history.save(_host.historyFile);
        }
        _commandLine.clear();
    }

    /**
     * Runs a command, a line or several, through the console action. The lines the game echoed of it as it was given
     * are marked, and a refusal is a line of its own, in the error color. The output follows again.
     */
    void ConsoleView::runCommand(const std::string& command)
    {
        const auto before = _host.lines->lastNumber();
        const auto result = _host.run(command);
        takeNewLines();
        const auto commands = commandLines(command);
        for (auto& line : _lines) {
            if (line.number > before && std::ranges::find(commands, line.text) != commands.end()) {
                line.echo = true;
            }
        }
        if (result.status != actions::ResultStatus::Done) {
            _lines.push_back({ .text = result.message, .error = true });
        }
        _follow = true;
        _unseen = 0;
    }

    /**
     * Takes the lines the console printed since the last frame, the oldest dropped past what the ring keeps, and counts
     * them while the output does not follow.
     */
    void ConsoleView::takeNewLines()
    {
        for (auto& line : _host.lines->since(_lastTaken)) {
            _lastTaken = line.number;
            _lines.push_back({ .number = line.number, .text = std::move(line.text) });
            if (!_follow) {
                ++_unseen;
            }
        }
        while (_lines.size() > KEPT_LINES) {
            _lines.pop_front();
        }
    }

    /**
     * Everything the console printed, on the track: a command echoed after `>`, its output muted, a refusal in the
     * error color. It follows new lines, and stops as it is scrolled up, then Latest at its foot says how many came.
     */
    std::optional<ui::PointedRow> ConsoleView::drawOutput(const ImVec2& pos, const float width, const float height)
    {
        std::optional<ui::PointedRow> pointed;
        const float fontSize = look().detailFontSize;
        const float lineHeight = std::round(fontSize * 1.3f);
        const float inset = look().space2;

        ImGui::SetCursorScreenPos(pos);
        ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::ColorConvertU32ToFloat4(colors().track));
        ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, look().frameRounding);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(inset, inset));
        // the lines touch, as the clipper takes each to be the line height and no more: a gap between them would make
        // the scroll it keeps differ from the lines drawn, and the output shake as it follows
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0.0f, 0.0f));
        if (ImGui::BeginChild("ConsoleOutput", ImVec2(width, height), ImGuiChildFlags_AlwaysUseWindowPadding, ImGuiWindowFlags_NoScrollbar)) {
            ImGui::PushFont(nullptr, fontSize);
            const ImU32 textColor = ImGui::GetColorU32(ImGuiCol_Text);
            const float textRight = ImGui::GetWindowPos().x + width - inset;
            ImGuiListClipper clipper;
            clipper.Begin(static_cast<int>(_lines.size()), lineHeight);
            while (clipper.Step()) {
                for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; ++i) {
                    const auto& line = _lines[static_cast<std::size_t>(i)];
                    const auto at = ImGui::GetCursorScreenPos();
                    const auto color = line.error ? colors().error : line.echo ? textColor : colors().muted;
                    controls::drawText(at.x, textRight, at.y, lineHeight, color, line.echo ? "> " + line.text : line.text);
                    ImGui::Dummy(ImVec2(width - inset * 2.0f, lineHeight));
                }
            }
            ImGui::PopFont();

            const float scroll = ImGui::GetScrollY();
            const float maxScroll = ImGui::GetScrollMaxY();
            if (ImGui::IsWindowHovered() && ImGui::GetIO().MouseWheel > 0.0f) {
                _follow = false;
            } else if (!_follow && scroll >= maxScroll - 1.0f && ImGui::GetIO().MouseWheel < 0.0f) {
                _follow = true;
                _unseen = 0;
            }
            if (_follow) {
                ImGui::SetScrollY(maxScroll);
            } else {
                // to the latest lines, at the foot of the output, over its lines: a down arrow, then how many came
                const auto label = _unseen > 0 ? g_strings.format(_unseen == 1 ? "console.latest.newOne" : "console.latest.new", _unseen) : g_strings.get("console.latest");
                const auto windowPos = ImGui::GetWindowPos();
                const float arrowWidth = look().controlHeight * 0.5f;
                const float buttonWidth = controls::textWidth(label) + arrowWidth + look().space3 * 2.0f + look().space1;
                const ImRect box(ImVec2(windowPos.x + width - inset - buttonWidth, windowPos.y + height - inset - look().controlHeight),
                    ImVec2(windowPos.x + width - inset, windowPos.y + height - inset));
                ImGui::SetCursorScreenPos(box.Min);
                if (ImGui::InvisibleButton("##latest", box.GetSize())) {
                    controls::get().pulse();
                    _follow = true;
                    _unseen = 0;
                }
                const bool hovered = ImGui::IsItemHovered();
                auto* drawList = ImGui::GetWindowDrawList();
                drawList->AddRectFilled(box.Min, box.Max, hovered ? colors().hover : colors().accent, look().frameRounding);
                const auto labelColor = hovered ? colors().accent : colors().onAccent;
                // the controls' down arrow, in the label's color: theirs is always the accent, the button's fill
                const ImVec2 arrow(box.Min.x + look().space3 + arrowWidth * 0.5f - controls::ARROW_SIZE * 0.5f, box.GetCenter().y - controls::ARROW_SIZE * 0.5f);
                drawList->AddTriangleFilled(ImVec2(arrow.x + 2.0f, arrow.y + 4.0f), ImVec2(arrow.x + 12.0f, arrow.y + 4.0f), ImVec2(arrow.x + 7.0f, arrow.y + 11.0f), labelColor);
                controls::drawText(box.Min.x + look().space3 + arrowWidth + look().space1, box.Max.x, box.Min.y, box.GetHeight(), labelColor, label);
                controls::targets().add(controls::target::BUTTON, g_strings.get("console.latest"), box);
                if (hovered) {
                    pointed = ui::PointedRow{ .text = g_strings.get("console.latest"), .help = g_strings.get("console.latest.help") };
                }
            }
            if (!pointed && ImGui::IsWindowHovered()) {
                pointed = ui::PointedRow{ .text = g_strings.get("console.output.name"), .help = g_strings.get("console.output.help") };
            }
        }
        ImGui::EndChild();
        ImGui::PopStyleVar(3);
        ImGui::PopStyleColor();
        return pointed;
    }

    /**
     * The console's selected reference, the command line on the framework's keyboard, then Earlier and Later, up and
     * down, which recall the history, and Run. The keyboard's Enter runs it too.
     */
    std::optional<ui::PointedRow> ConsoleView::drawCommandLine(const ImVec2& pos, const float width)
    {
        std::optional<ui::PointedRow> pointed;
        const float gap = look().space2;
        const auto earlierText = g_strings.get("console.earlier");
        const auto laterText = g_strings.get("console.later");
        const auto runText = g_strings.get("console.run");

        // the buttons from the right
        auto runBox = buttonBox(0.0f, pos.y, runText);
        runBox.TranslateX(pos.x + width - runBox.Max.x);
        const float arrowSize = look().controlHeight;
        const ImRect laterBox(ImVec2(runBox.Min.x - gap - arrowSize, pos.y), ImVec2(runBox.Min.x - gap, pos.y + arrowSize));
        const ImRect earlierBox(ImVec2(laterBox.Min.x - gap - arrowSize, pos.y), ImVec2(laterBox.Min.x - gap, pos.y + arrowSize));

        // the console's selected reference at the left, muted, which a command without a reference acts on
        const auto selected = _host.selectedReference();
        const auto selectedText = selected.empty() ? g_strings.get("console.noSelection") : selected;
        ImGui::PushFont(nullptr, look().detailFontSize);
        const float selectedWidth = std::min(controls::textWidth(selectedText), width * 0.3f);
        const ImRect selectedBox(pos, ImVec2(pos.x + selectedWidth, pos.y + look().controlHeight));
        controls::drawText(selectedBox.Min.x, selectedBox.Max.x, selectedBox.Min.y, selectedBox.GetHeight(), colors().muted, selectedText);
        ImGui::PopFont();
        if (ImGui::IsMouseHoveringRect(selectedBox.Min, selectedBox.Max) && ImGui::IsWindowHovered()) {
            pointed = ui::PointedRow{ .text = g_strings.get("console.selected"), .help = g_strings.get("console.selected.help") };
        }

        const ImRect fieldBox(ImVec2(selectedBox.Max.x + gap, pos.y), ImVec2(earlierBox.Min.x - gap, pos.y + look().controlHeight));

        const auto id = ImGui::GetID(COMMAND_ID);
        _commandId = id;
        const bool edited = controls::get().isTextEdited(id);
        bool pressed = false;
        if (!edited) {
            ImGui::SetCursorScreenPos(fieldBox.Min);
            pressed = ImGui::InvisibleButton(COMMAND_ID, fieldBox.GetSize());
            if (ImGui::IsItemHovered()) {
                pointed = ui::PointedRow{ .text = g_strings.get("console.commandLine"), .help = g_strings.get("console.commandLine.help") };
            }
            controls::targets().add(controls::target::ROW, "console.commandLine", fieldBox);
        }
        const auto edit = controls::textEdit(id, fieldBox, pressed, _commandLine, { .maxLength = COMMAND_MAX_LENGTH });
        if (edit.write) {
            _commandLine = *edit.write;
        }
        if (pressed) {
            controls::get().pulse();
        }
        if (!controls::get().isTextEdited(id)) {
            if (_commandLine.empty()) {
                controls::drawFrame(fieldBox);
                ImGui::PushFont(nullptr, look().detailFontSize);
                controls::drawText(fieldBox.Min.x + controls::textInputPadding(),
                    fieldBox.Max.x,
                    fieldBox.Min.y,
                    fieldBox.GetHeight(),
                    colors().muted,
                    g_strings.get("console.commandLine.placeholder"));
                ImGui::PopFont();
            } else {
                controls::drawTextInput(fieldBox, _commandLine, controls::Tone::Normal);
            }
        }
        // the keyboard's Enter ends the edit and runs the line
        const bool enter = _wasEdited && !controls::get().isTextEdited(id) && (ImGui::IsKeyPressed(ImGuiKey_Enter) || ImGui::IsKeyPressed(ImGuiKey_KeypadEnter));
        _wasEdited = controls::get().isTextEdited(id);

        bool hovered = false;
        if (arrowButton("##earlier", earlierBox, true, _history.hasEarlier(), earlierText, hovered)) {
            if (const auto recalled = _history.earlier()) {
                setCommandLine(*recalled);
            }
        }
        if (hovered) {
            pointed = ui::PointedRow{ .text = earlierText, .help = g_strings.get("console.earlier.help") };
        }
        if (arrowButton("##later", laterBox, false, _history.hasLater(), laterText, hovered)) {
            if (const auto recalled = _history.later()) {
                setCommandLine(*recalled);
            }
        }
        if (hovered) {
            pointed = ui::PointedRow{ .text = laterText, .help = g_strings.get("console.later.help") };
        }
        ImGui::BeginDisabled(_commandLine.empty() && !edited);
        const bool run = controls::button(runText.c_str(), runBox, controls::ButtonLook::Primary);
        ImGui::EndDisabled();
        if (ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
            pointed = ui::PointedRow{ .text = runText, .help = g_strings.get("console.run.help") };
        }
        if ((run || enter) && !_commandLine.empty()) {
            if (controls::get().isTextEdited(id)) {
                controls::get().endTextEdit();
            }
            runCommandLine();
        }
        return pointed;
    }
}
