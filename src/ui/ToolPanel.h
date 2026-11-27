#pragma once

#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <imgui.h>

#include "HelpLine.h"
#include "Navigation.h"
#include "Pages.h"
#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"
#include "search/Search.h"

namespace cheat_tools_vr::ui
{
    /**
     * What the title bar's Minimize and Close do, which the host does: the panel does not know the game.
     */
    struct PanelActions
    {
        std::function<void()> minimize;
        std::function<void()> close;
    };

    /**
     * The content of the panel, drawn with ImGui as the design system's ToolPanel: the title bar with its breadcrumbs,
     * Minimize and Close; the area list beside the content pane, which shows the front page or a page of an area; and
     * the help line at the foot. Each row runs its action through the registry, and the front page lists what the
     * session tracker has on, with Reset all. It knows nothing of the game, so a test draws it too.
     */
    class ToolPanel
    {
    public:
        /**
         * The result of an action, under the name the panel shows it by, which the help line tells.
         */
        struct ShownResult
        {
            std::string name;
            actions::ActionResult result;
        };

        ToolPanel(actions::ActionRegistry& registry, actions::SessionTracker& tracker)
            : _registry(registry),
              _tracker(tracker)
        {}

        void setAreas(std::vector<Area> areas);

        void setActions(PanelActions actions)
        {
            _actions = std::move(actions);
        }

        void draw();
        bool back();
        void reset();
        bool openFrontPage();
        bool openPage(std::size_t area, std::size_t page);
        void setSearchQuery(std::string query);
        actions::ActionResult resetAll();
        void showResult(const std::string& actionId, actions::ActionResult result);

        [[nodiscard]] const std::vector<Area>& areas() const
        {
            return _areas;
        }

        [[nodiscard]] const Selection& selection() const
        {
            return _navigation.selection();
        }

        [[nodiscard]] const HelpLine& helpLine() const
        {
            return _helpLine;
        }

        [[nodiscard]] const std::string& searchQuery() const
        {
            return _query;
        }

        [[nodiscard]] const std::optional<ShownResult>& lastResult() const
        {
            return _lastResult;
        }

        /**
         * Whether a press did something in the frame that was drawn last: it showed another page, ran an action, or
         * minimized or closed the panel. It is the frame the hand that points gets its pulse in.
         */
        [[nodiscard]] bool pressActed() const
        {
            return _pressActed;
        }

    private:
        /**
         * What the drawing of a part tells, which the panel acts on once all of it is drawn.
         */
        struct Drawn
        {
            std::optional<PointedRow> pointed;
            // the ray is on the part's rows, gaps included, where the help line keeps the row it has
            bool onRows = false;
        };

        Drawn drawTitleBar();
        Drawn drawAreaList(float height);
        void drawSearchField(float rowWidth, Drawn& drawn);
        void drawFoundAreas(float rowWidth, Drawn& drawn, std::optional<std::pair<std::size_t, std::size_t>>& pressed);
        void drawAreaRows(std::size_t areaPlace, const search::AreaFound* found, float rowWidth, Drawn& drawn, std::optional<std::pair<std::size_t, std::size_t>>& pressed);
        Drawn drawContent(float height);
        Drawn drawFrontPage();
        Drawn drawPage(const Area& area, const Page& page);
        void drawPageHelp(const std::string& key);
        void drawMutedText(const std::string& text);
        void updateSearch();
        [[nodiscard]] const search::PageFound* shownPageFound() const;
        PointedRow pointedRow(const std::string& name, const std::string& help, const std::string& resultKey) const;
        void keepResult(const std::string& key, const std::string& name, actions::ActionResult result);
        void rememberResult(const std::string& key, const std::string& name, actions::ActionResult result);
        std::size_t onCount(const Page& page) const;
        std::optional<std::pair<const Area*, const Page*>> pageOf(const std::string& actionId) const;
        void pageShown();

        actions::ActionRegistry& _registry;
        actions::SessionTracker& _tracker;
        std::vector<Area> _areas;
        PanelActions _actions;
        Navigation _navigation;
        HelpLine _helpLine;

        // the result of each row's action by the row's key, until the row runs again or the page is left, and the last
        // result of the session, which the help line tells while the ray is off the rows
        std::map<std::string, ShownResult> _rowResults;
        std::optional<ShownResult> _lastResult;

        // the ids of the actions that are on, as the tracker had them as the frame began
        std::vector<std::string> _onIds;

        // the search field's query as it is typed, and its text input's id; the query as it was last searched, and what
        // it found, searched again as it changes or the areas do
        std::string _query;
        ImGuiID _queryId = 0;
        std::string _searchedText;
        search::SearchQuery _searchQuery;
        search::PanelFound _found;
        bool _searchStale = true;

        // what a press on Minimize or Close asks, done after the frame is drawn
        std::function<void()> _afterFrame;

        // another page is shown since the last draw, which starts at its top
        bool _pageChanged = true;
        bool _pressActed = false;
    };
}
