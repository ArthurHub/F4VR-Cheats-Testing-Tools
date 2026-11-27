#include "ToolPanel.h"

#include <algorithm>
#include <array>
#include <utility>

#include <imgui_internal.h>

#include "Drawing.h"
#include "Rows.h"
#include "Theme.h"
#include "imgui/controls/Footers.h"
#include "imgui/controls/Icons.h"
#include "imgui/controls/Panes.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Targets.h"
#include "imgui/controls/Text.h"
#include "imgui/controls/TitleBars.h"
#include "imgui/controls/Tree.h"
#include "strings/Strings.h"

namespace
{
    using cheat_tools_vr::strings::g_strings;

    // the kinds of the area list's targets, for devbench: an area by its id, a page by `<area>.<page>`
    constexpr std::string_view AREA_TARGET = "area";
    constexpr std::string_view PAGE_TARGET = "page";

    // the key of the front page's Reset all row, its target's too
    constexpr auto RESET_ALL_KEY = "frontPage.resetAll";

    /**
     * The text of a key where the strings have one, and empty where they have none, as an optional help.
     */
    std::string optionalText(const std::string& key)
    {
        return g_strings.has(key) ? g_strings.get(key) : std::string();
    }
}

namespace cheat_tools_vr::ui
{
    /**
     * Sets the areas of the area list, as the shipped milestones have them. A selection whose page is gone shows the
     * front page.
     */
    void ToolPanel::setAreas(std::vector<Area> areas)
    {
        _areas = std::move(areas);
        const auto before = _navigation.selection();
        _navigation.fit(_areas);
        if (_navigation.selection() != before) {
            pageShown();
        }
    }

    /**
     * Draws one frame of the panel: the title bar, the area list and the content pane side by side, and the help line.
     * Minimize and Close are done after the frame is drawn, as they may take the panel away.
     */
    void ToolPanel::draw()
    {
        _pressActed = false;
        _onIds.clear();
        for (const auto action : _tracker.onActions()) {
            _onIds.push_back(action->id);
        }

        auto title = drawTitleBar();
        // the body stands a little further from the title bar than a row from a row
        ImGui::SetCursorPosY(ImGui::GetCursorPosY() + look().space3 - ImGui::GetStyle().ItemSpacing.y);
        const auto bodyPos = ImGui::GetCursorScreenPos();
        const float bodyHeight = ImGui::GetContentRegionAvail().y - look().space3 - theme::FOOTER_HEIGHT;

        auto areaList = drawAreaList(bodyHeight);
        ImGui::SameLine(0.0f, look().space4);
        auto content = drawContent(bodyHeight);

        auto pointed = content.pointed ? std::move(content.pointed) : areaList.pointed ? std::move(areaList.pointed) : std::move(title.pointed);
        if (pointed) {
            _helpLine.show(*pointed);
        } else if (!content.onRows && !areaList.onRows) {
            if (_lastResult) {
                _helpLine.show({ .text = _lastResult->name, .help = {}, .result = _lastResult->result.message, .status = _lastResult->result.status });
            } else {
                _helpLine.show({ .text = {}, .help = g_strings.get("panel.idle") });
            }
        }

        const auto footer = controls::footer(ImVec2(bodyPos.x, bodyPos.y + bodyHeight + look().space3), {}, theme::FOOTER_HEIGHT);
        _helpLine.draw(footer.left.Min, footer.left.GetWidth());

        if (const auto after = std::exchange(_afterFrame, nullptr)) {
            after();
        }
    }

    /**
     * The breadcrumbs, `CHEATS AND TESTING » <area> » <page>`, and Minimize and Close. The first crumb opens the front
     * page and is the selected one while it is open; an area's crumb opens its first page, and an area with one page has
     * no page crumb. A press on Minimize or Close calls the host's.
     */
    ToolPanel::Drawn ToolPanel::drawTitleBar()
    {
        const auto& selection = _navigation.selection();
        std::vector<std::string> texts{ g_strings.get("panel.title") };
        std::vector<controls::Crumb> crumbs;
        if (selection.isFrontPage()) {
            crumbs.push_back({ .text = texts[0], .look = controls::CrumbLook::Selected });
        } else {
            const auto& area = _areas[*selection.area];
            const bool hasPageCrumb = area.pages.size() > 1;
            texts.push_back(g_strings.get(areaKey(area)));
            if (hasPageCrumb) {
                texts.push_back(g_strings.get(pageKey(area, area.pages[selection.page])));
            }
            for (std::size_t place = 0; place < texts.size(); ++place) {
                crumbs.push_back({ .text = texts[place], .look = place + 1 == texts.size() ? controls::CrumbLook::Current : controls::CrumbLook::Link });
            }
        }

        // from the right of the bar
        const std::array buttons{ controls::TitleButton{ .name = "Close", .icon = controls::Icon::Cross },
            controls::TitleButton{ .name = "Minimize", .icon = controls::Icon::Minimize } };
        const std::array buttonKeys{ "panel.close", "panel.minimize" };
        const auto bar = controls::titleBar({ .crumbs = crumbs, .buttons = buttons, .height = theme::TITLEBAR_HEIGHT });

        if (bar.pressedCrumb == 0u) {
            _pressActed = openFrontPage() || _pressActed;
        } else if (bar.pressedCrumb == 1u && selection.area) {
            _pressActed = openPage(*selection.area, 0) || _pressActed;
        }
        if (bar.pressedButton) {
            _pressActed = true;
            // after the frame: the host may take the panel away
            _afterFrame = *bar.pressedButton == 0 ? _actions.close : _actions.minimize;
        }
        Drawn drawn;
        if (bar.pointedButton) {
            const std::string key = buttonKeys[*bar.pointedButton];
            drawn.pointed = PointedRow{ .text = g_strings.get(key), .help = g_strings.get(key + ".help") };
        }
        return drawn;
    }

    /**
     * The area list: a row for each area, and under the open one the rows of its pages, as Mods Config's tree. An area
     * with one page has no arrow and is itself the selected row. A row whose page has something on has the amber dot
     * and how many, as has a closed area for all its pages.
     */
    ToolPanel::Drawn ToolPanel::drawAreaList(const float height)
    {
        Drawn drawn;
        const auto& selection = _navigation.selection();
        const float rowWidth = controls::navRowWidth(theme::NAV_WIDTH);
        std::optional<std::pair<std::size_t, std::size_t>> pressed;
        if (controls::beginNavPane("Areas", theme::NAV_WIDTH, height)) {
            drawn.onRows = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
            if (controls::beginNavRows("AreaRows", theme::NAV_WIDTH)) {
                for (std::size_t areaPlace = 0; areaPlace < _areas.size(); ++areaPlace) {
                    const auto& area = _areas[areaPlace];
                    const bool open = selection.area == areaPlace;
                    const bool hasPages = area.pages.size() > 1;
                    std::size_t count = 0;
                    if (!open || !hasPages) {
                        for (const auto& page : area.pages) {
                            count += onCount(page);
                        }
                    }
                    const auto name = g_strings.get(areaKey(area));
                    ImGui::PushID(static_cast<int>(areaPlace));
                    const auto row = controls::treeRow({ .name = name,
                                                           .level = 0,
                                                           .arrow = !hasPages ? controls::TreeArrow::None
                                                                    : open    ? controls::TreeArrow::Open
                                                                              : controls::TreeArrow::Closed,
                                                           .selected = open && !hasPages,
                                                           .show = _pageChanged && open && !hasPages,
                                                           .dot = count > 0,
                                                           .count = count },
                        rowWidth);
                    controls::targets().add(AREA_TARGET, area.id, ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()));
                    if (row.pressed) {
                        pressed = { areaPlace, 0 };
                    }
                    if (row.pointed) {
                        drawn.pointed = PointedRow{ .text = name, .help = optionalText(areaKey(area) + ".help") };
                    }
                    for (std::size_t pagePlace = 0; open && hasPages && pagePlace < area.pages.size(); ++pagePlace) {
                        const auto& page = area.pages[pagePlace];
                        const auto pageCount = onCount(page);
                        const auto pageName = g_strings.get(pageKey(area, page));
                        ImGui::PushID(static_cast<int>(pagePlace));
                        const auto pageRow = controls::treeRow({ .name = pageName,
                                                                   .level = 1,
                                                                   .selected = selection.page == pagePlace,
                                                                   .show = _pageChanged && selection.page == pagePlace,
                                                                   .dot = pageCount > 0,
                                                                   .count = pageCount },
                            rowWidth);
                        controls::targets().add(PAGE_TARGET, area.id + "." + page.id, ImRect(ImGui::GetItemRectMin(), ImGui::GetItemRectMax()));
                        if (pageRow.pressed) {
                            pressed = { areaPlace, pagePlace };
                        }
                        if (pageRow.pointed) {
                            drawn.pointed = PointedRow{ .text = pageName, .help = optionalText(pageKey(area, page) + ".help") };
                        }
                        ImGui::PopID();
                    }
                    ImGui::PopID();
                }
            }
            controls::endNavRows();
        }
        controls::endNavPane();
        if (pressed) {
            _pressActed = openPage(pressed->first, pressed->second) || _pressActed;
        }
        return drawn;
    }

    /**
     * The content pane: the front page, or the selected page. A page that was just shown starts at its top.
     */
    ToolPanel::Drawn ToolPanel::drawContent(const float height)
    {
        const auto scrollTo = std::exchange(_pageChanged, false) ? std::optional(0.0f) : std::nullopt;
        Drawn drawn;
        if (controls::beginContentPane("Content", height, scrollTo)) {
            const bool onRows = ImGui::IsWindowHovered();
            const auto& selection = _navigation.selection();
            if (selection.isFrontPage()) {
                drawn = drawFrontPage();
            } else {
                const auto& area = _areas[*selection.area];
                drawn = drawPage(area, area.pages[selection.page]);
            }
            drawn.onRows = onRows;
        }
        controls::endContentPane();
        return drawn;
    }

    /**
     * The front page: what the mod has on, each with its own Turn off, then Reset all. With nothing on it says so, and
     * Reset all is disabled. The other sections (the last action, what was spawned, the saves) come with their
     * milestones.
     */
    ToolPanel::Drawn ToolPanel::drawFrontPage()
    {
        Drawn drawn;
        controls::sectionHeading(g_strings.get("frontPage.changed"), ImGui::GetCursorScreenPos().x + controls::rowWidth());
        if (_onIds.empty()) {
            drawPageHelp("frontPage.nothingChanged");
        }
        const auto turnOffText = g_strings.get("frontPage.turnOff");
        for (const auto& id : _onIds) {
            const auto name = g_strings.get(actionKey(id));
            const auto row = buttonRow(id, name, turnOffText, { .dot = true, .tone = controls::Tone::Warning });
            if (row.pressed) {
                keepResult(id, name, _tracker.turnOff(id));
            }
            if (ImGui::IsItemHovered()) {
                const auto where = pageOf(id);
                const auto help = where ? g_strings.format("frontPage.onHelp", g_strings.get(areaKey(*where->first)), g_strings.get(pageKey(*where->first, *where->second)))
                                        : g_strings.get("frontPage.turnOffHelp");
                drawn.pointed = pointedRow(name, help, id);
            }
        }

        const auto resetName = g_strings.get(RESET_ALL_KEY);
        const auto row = buttonRow(RESET_ALL_KEY, resetName, g_strings.get("frontPage.resetButton"), { .disabled = _onIds.empty() });
        if (row.pressed) {
            const auto entries = _tracker.resetAll();
            std::size_t turnedOff = 0;
            const actions::ActionResult* notDone = nullptr;
            for (const auto& entry : entries) {
                if (entry.result.isDone()) {
                    ++turnedOff;
                } else if (!notDone) {
                    notDone = &entry.result;
                }
            }
            keepResult(RESET_ALL_KEY,
                resetName,
                notDone ? actions::ActionResult::failed(g_strings.format("frontPage.resetFailed", entries.size() - turnedOff, notDone->message))
                        : actions::ActionResult::done(g_strings.format("frontPage.resetDone", turnedOff)));
        }
        if (ImGui::IsItemHovered()) {
            drawn.pointed =
                pointedRow(resetName, _onIds.empty() ? g_strings.get("frontPage.resetAllNone") : g_strings.format("frontPage.resetAllHelp", _onIds.size()), RESET_ALL_KEY);
        }
        return drawn;
    }

    /**
     * A page of an area: its help, then a row for each of its actions that is registered. A switch shows whether its
     * action is on, in amber with the dot while it is, and a press flips it; an action row runs its action with the
     * defaults of its parameters. Each run's result stays with its row until the row runs again or the page is left.
     */
    ToolPanel::Drawn ToolPanel::drawPage(const Area& area, const Page& page)
    {
        Drawn drawn;
        drawPageHelp(pageKey(area, page) + ".help");
        const auto runText = g_strings.get("row.run");
        for (const auto& pageRow : page.rows) {
            const auto action = _registry.find(pageRow.actionId);
            if (!action) {
                continue;
            }
            const auto key = actionKey(action->id);
            const auto name = g_strings.get(key);
            if (pageRow.kind == RowKind::Switch) {
                const bool on = action->isOn && action->isOn();
                const auto row = switchRow(action->id, name, on, { .dot = on, .tone = on ? controls::Tone::Warning : controls::Tone::Normal });
                if (row.pressed) {
                    keepResult(action->id, name, _registry.run(action->id, { { "on", !on } }));
                }
            } else {
                const auto buttonKey = key + ".button";
                const auto row = buttonRow(action->id, name, g_strings.has(buttonKey) ? g_strings.get(buttonKey) : runText);
                if (row.pressed) {
                    keepResult(action->id, name, _registry.run(action->id));
                }
            }
            if (ImGui::IsItemHovered()) {
                drawn.pointed = pointedRow(name, optionalText(key + ".help"), action->id);
            }
        }
        return drawn;
    }

    /**
     * A text of the strings in the muted color, wrapped to the rows' width, as a page's help or an empty section's line.
     * A key the strings do not have draws nothing.
     */
    void ToolPanel::drawPageHelp(const std::string& key)
    {
        if (!g_strings.has(key)) {
            return;
        }
        const auto text = g_strings.get(key);
        const std::array pieces{ controls::TextPiece{ .text = text, .color = colors().muted } };
        const auto pos = ImGui::GetCursorScreenPos();
        const float width = controls::rowWidth();
        const float height =
            controls::drawWrappedText(pieces, controls::TextAlign::Left, ImVec2(pos.x + controls::headingTextInset(), pos.y), width - controls::headingTextInset());
        ImGui::Dummy(ImVec2(width, height));
    }

    /**
     * What the help line tells of a row the ray is on: its name, the result its row keeps, and its help.
     */
    PointedRow ToolPanel::pointedRow(const std::string& name, const std::string& help, const std::string& resultKey) const
    {
        PointedRow row{ .text = name, .help = help };
        if (const auto found = _rowResults.find(resultKey); found != _rowResults.end()) {
            row.result = found->second.result.message;
            row.status = found->second.result.status;
        }
        return row;
    }

    /**
     * Keeps a run's result with its row, and as the session's last result.
     */
    void ToolPanel::keepResult(const std::string& key, const std::string& name, actions::ActionResult result)
    {
        _pressActed = true;
        _lastResult = RowResult{ .name = name, .result = result };
        _rowResults[key] = RowResult{ .name = name, .result = std::move(result) };
    }

    /**
     * How many of a page's rows are on, as the frame began.
     */
    std::size_t ToolPanel::onCount(const Page& page) const
    {
        std::size_t count = 0;
        for (const auto& row : page.rows) {
            count += std::ranges::count(_onIds, row.actionId);
        }
        return count;
    }

    /**
     * The first page with a row of the action, for where the front page says it lives.
     */
    std::optional<std::pair<const Area*, const Page*>> ToolPanel::pageOf(const std::string& actionId) const
    {
        for (const auto& area : _areas) {
            for (const auto& page : area.pages) {
                if (std::ranges::any_of(page.rows, [&](const PageRow& row) {
                        return row.actionId == actionId;
                    })) {
                    return std::pair{ &area, &page };
                }
            }
        }
        return std::nullopt;
    }

    /**
     * One step back, as a tap of the grip asks: an open list or a drag first, then a page to its area's first page and
     * that to the front page. Returns false on the front page, where Back closes the panel, which is the host's to do.
     */
    bool ToolPanel::back()
    {
        if (controls::get().back()) {
            return true;
        }
        if (_navigation.back()) {
            pageShown();
            return true;
        }
        return false;
    }

    /**
     * Shows the front page with nothing kept of the pages before, as the panel opens after a Close.
     */
    void ToolPanel::reset()
    {
        _navigation.openFrontPage();
        pageShown();
    }

    bool ToolPanel::openFrontPage()
    {
        if (!_navigation.openFrontPage()) {
            return false;
        }
        pageShown();
        return true;
    }

    /**
     * Opens a page of an area by their places. One out of the list, or the page that is shown, changes nothing.
     */
    bool ToolPanel::openPage(const std::size_t area, const std::size_t page)
    {
        if (!_navigation.openPage(_areas, area, page)) {
            return false;
        }
        pageShown();
        return true;
    }

    /**
     * Another page is shown: the results of the rows before are dropped, and it starts at its top.
     */
    void ToolPanel::pageShown()
    {
        _rowResults.clear();
        _pageChanged = true;
    }
}
