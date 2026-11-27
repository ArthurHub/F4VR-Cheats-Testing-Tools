#pragma once

#include <string>

#include <imgui.h>

#include "actions/Action.h"

namespace cheat_tools_vr::ui
{
    /**
     * What the help line tells of a row: its name, the result of its action where it has one, and its help.
     */
    struct PointedRow
    {
        std::string text;
        std::string help;
        std::string result = {};
        actions::ResultStatus status = actions::ResultStatus::Done;
    };

    /**
     * The help line at the foot of every page, Mods Config FO4 VR's: `Name: help`, with a row's result first, after
     * its mark. It keeps the row it was last given, so the line does not change while the ray is in the gap between two
     * rows; the panel gives it the last result, or what the line is for, while the ray is off the rows.
     */
    class HelpLine
    {
    public:
        void show(const PointedRow& row);
        void draw(const ImVec2& at, float lineWidth) const;
        [[nodiscard]] std::string text() const;

    private:
        // the row's name, with the colon and the space that stand before what follows it, its result, with the space
        // before a help, and its help
        std::string _name;
        std::string _result;
        std::string _help;
        actions::ResultStatus _status = actions::ResultStatus::Done;
    };
}
