#include "HelpLine.h"

#include <array>

#include "Drawing.h"
#include "Theme.h"
#include "core/imgui/controls/Footers.h"
#include "core/imgui/controls/Marks.h"
#include "core/imgui/controls/Text.h"

namespace cheats_tools::ui
{
    /**
     * Shows a row's name, the result of its action and its help. A row with only a name is its name alone, which a row
     * that ends in an ellipsis has in full here.
     */
    void HelpLine::show(const PointedRow& row)
    {
        _name = row.text;
        if (!_name.empty() && (!row.help.empty() || !row.result.empty())) {
            _name += ": ";
        }
        _result = row.result;
        if (!_result.empty() && !row.help.empty()) {
            _result += ' ';
        }
        _help = row.help;
        _status = row.status;
    }

    /**
     * Draws the line from a place at the top of the footer, in the middle of the footer's height, fitted by the
     * framework's `drawHelpText`: two lines of body text at most, a help that needs a third in the detail size, where
     * three lines fit, and a longer one ending in an ellipsis. A done result is green after the info mark, a refused one amber after the warning mark, and a
     * failed one turns the whole line red after the error mark.
     */
    void HelpLine::draw(const ImVec2& at, const float lineWidth) const
    {
        using actions::ResultStatus;
        const bool hasResult = !_result.empty();
        const bool failed = hasResult && _status == ResultStatus::Failed;
        const auto mark = !hasResult ? controls::Mark::None : failed ? controls::Mark::Error : _status == ResultStatus::Refused ? controls::Mark::Warning : controls::Mark::Info;
        const auto resultColor = failed ? colors().error : _status == ResultStatus::Refused ? colors().warning : colors().accent;
        const std::array pieces{ controls::TextPiece{ .text = _name, .color = failed ? colors().error : colors().accent },
            controls::TextPiece{ .text = {}, .color = resultColor, .mark = mark },
            controls::TextPiece{ .text = _result, .color = resultColor },
            controls::TextPiece{ .text = _help, .color = failed ? colors().error : colors().muted } };
        controls::drawHelpText(pieces, ImRect(at.x, at.y, at.x + lineWidth, at.y + theme::FOOTER_HEIGHT));
    }

    /**
     * The text of the line, as it is shown before it is wrapped and cut, without the mark.
     */
    std::string HelpLine::text() const
    {
        return _name + _result + _help;
    }
}
