#pragma once

#include <cstddef>
#include <functional>
#include <optional>
#include <set>
#include <vector>

#include <imgui.h>

#include "WeatherActions.h"
#include "actions/Action.h"
#include "search/Search.h"
#include "ui/ActionRows.h"
#include "ui/PageView.h"
#include "world/WeatherList.h"

namespace cheats_tools::areas::world
{
    /**
     * What World » Weather asks of the game, which a test gives without one.
     */
    struct WeatherHost
    {
        // the load order's weathers, read on the first call; null before the game's data is loaded
        std::function<const cheats_tools::world::WeatherList*()> list;
        // the weather showing now; none while no game is loaded
        std::function<std::optional<WeatherNow>()> now;
        // whether Hold the weather is on
        std::function<bool()> held;
        // runs Hold the weather, on or off, as its switch does, and has its result told
        std::function<actions::ActionResult(bool on)> hold;
        // runs Set with a weather, blended in or at once, as its row does, and has its result told
        std::function<actions::ActionResult(const cheats_tools::world::Weather& weather, bool blend)> set;
    };

    /**
     * World » Weather, as the design system's WeatherPage, the whole page one scrolling pane: the Weather section, folding,
     * the weather showing now, Hold the weather and Blend in; then the load order's weathers in sections folding by kind, each with its count, which the panel's
     * search narrows. A weather's row is its name, the Now tag on the one showing, Set and the star.
     */
    class WeatherView : public ui::PageView
    {
    public:
        explicit WeatherView(WeatherHost host)
            : _host(std::move(host))
        {}

        std::optional<ui::PointedRow> draw(float width, float height) override;
        std::size_t search(const search::SearchQuery& query) override;
        void shown(bool searching) override;

        // the places of the weathers the list shows, in its order, as it last took them
        [[nodiscard]] const std::vector<std::size_t>& shownWeathers() const
        {
            return _shown;
        }

        // whether Set blends a weather in, kept while the game runs
        [[nodiscard]] bool blend() const
        {
            return _blend;
        }

    private:
        /**
         * A section of the list: a kind, and its weathers that the query finds.
         */
        struct Section
        {
            cheats_tools::world::WeatherKind kind = cheats_tools::world::WeatherKind::Other;
            std::vector<std::size_t> weathers;
        };

        void refresh(const cheats_tools::world::WeatherList& list);
        std::set<cheats_tools::world::WeatherKind>& folds();
        std::optional<ui::PointedRow> drawWeatherHeading(float width);
        std::optional<ui::PointedRow> drawWeatherRows(const std::optional<WeatherNow>& now, float left, float top);
        std::optional<ui::PointedRow> drawHeading(const Section& section, float width);
        std::optional<ui::PointedRow> drawWeather(const cheats_tools::world::WeatherList& list, std::size_t place, const std::optional<WeatherNow>& now);

        WeatherHost _host;
        search::SearchQuery _query;
        bool _blend = false;

        // whether the Weather section is folded, kept for the session
        bool _weatherFolded = false;

        // the sections with weathers the query finds, and those weathers in the list's order, taken again as the query
        // or the list changes
        std::vector<Section> _sections;
        std::vector<std::size_t> _shown;
        const cheats_tools::world::WeatherList* _shownList = nullptr;
        bool _stale = true;
        bool _scrollToTop = false;

        // the folded kinds, kept for the session; and those folded while the query is typed, which start open
        std::set<cheats_tools::world::WeatherKind> _folded;
        std::set<cheats_tools::world::WeatherKind> _searchFolded;

        // the last result of a row, its mark on the row until it is read: a weather's Set, by its place, or Hold the
        // weather's
        std::optional<std::size_t> _resultWeather;
        bool _resultHold = false;
        ui::RowResult _result;
    };
}
