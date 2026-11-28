#pragma once

#include <cstdint>
#include <deque>
#include <filesystem>
#include <functional>
#include <string>

#include <imgui.h>

#include "CommandHistory.h"
#include "ConsoleShortcuts.h"
#include "actions/Action.h"
#include "f4vr/ConsoleLines.h"
#include "ui/PageView.h"

namespace cheat_tools_vr::areas::developer::console
{
    /**
     * What the Console page asks of the game, which a test gives without one.
     */
    struct ConsoleViewHost
    {
        // starts copying the console's output, once; false where it could not
        std::function<bool()> startCapture;
        // the console's selected reference as shown, empty for none
        std::function<std::string()> selectedReference;
        // runs the console action with a command, as a press does, and has its result told
        std::function<actions::ActionResult(const std::string& command)> run;
        const f4cf::f4vr::ConsoleLines* lines = nullptr;
        // the history's file, empty for none
        std::filesystem::path historyFile;
        // the shortcuts' file, read as their list opens, empty for none
        std::filesystem::path shortcutsFile;
    };

    /**
     * Developer » Console, as the design system's ConsolePage, top to bottom: everything the console prints, the
     * shortcuts folding under a heading, each a row with Run and the favorite star, and the command line with the
     * console's selected reference inside it, Earlier, Later and Run. The output follows new lines until it is scrolled
     * up, then counts them on a button at its foot that goes down to the latest. A command run from here is echoed after
     * `>`, and a refusal is a line in the error color.
     */
    class ConsoleView : public ui::PageView
    {
    public:
        explicit ConsoleView(ConsoleViewHost host);

        std::optional<ui::PointedRow> draw(float width, float height) override;

        void setCommandLine(std::string text);
        void runCommandLine();

        [[nodiscard]] const std::string& commandLine() const
        {
            return _commandLine;
        }

        [[nodiscard]] const CommandHistory& history() const
        {
            return _history;
        }

        [[nodiscard]] bool following() const
        {
            return _follow;
        }

        [[nodiscard]] bool shortcutsFolded() const
        {
            return _shortcutsFolded;
        }

    private:
        /**
         * A line of the output: one the console printed, by its number, or the view's own note of a refusal.
         */
        struct Line
        {
            std::uint64_t number = 0;
            std::string text;
            bool echo = false;
            bool error = false;
        };

        void runCommand(const std::string& command);
        void takeNewLines();
        void readShortcutsFile();
        [[nodiscard]] float shortcutRowsHeight() const;
        std::optional<ui::PointedRow> drawShortcutsHeading(const ImVec2& pos, float width);
        std::optional<ui::PointedRow> drawShortcuts(const ImVec2& pos, float width);
        std::optional<ui::PointedRow> drawOutput(const ImVec2& pos, float width, float height);
        std::optional<ui::PointedRow> drawLatest(const ImVec2& corner);
        std::optional<ui::PointedRow> drawCommandLine(const ImVec2& pos, float width);

        ConsoleViewHost _host;
        CommandHistory _history;
        std::deque<Line> _lines;
        std::uint64_t _lastTaken = 0;
        std::string _commandLine;
        bool _follow = true;
        std::size_t _unseen = 0;
        bool _wasEdited = false;
        bool _captureFailedShown = false;

        // the shortcuts as their file was last read, as the page is first drawn and as they open, and the commands each
        // runs as the help line tells them; whether they are folded, as they start, kept while the game runs
        std::vector<Shortcut> _shortcuts;
        std::vector<std::string> _shortcutCommands;
        bool _shortcutsRead = false;
        bool _shortcutsFolded = true;
        // the command line's text input, as the last frame drew it
        ImGuiID _commandId = 0;
    };
}
