#include "FavoriteStars.h"

#include <variant>

namespace
{
    cheats_tools::ui::FavoriteStars* g_stars = nullptr;
}

namespace cheats_tools::ui
{
    /**
     * Stars over the registry's favorites, read with `read`. They follow every run of the favorites' own actions.
     */
    FavoriteStars::FavoriteStars(actions::ActionRegistry& registry, Read read)
        : _registry(registry),
          _read(std::move(read))
    {
        _registry.addRunListener([this](const actions::Action& action, const actions::Params&, const actions::ActionResult&) {
            if (action.id == favorites::ADD_FAVORITE || action.id == favorites::REMOVE_FAVORITE) {
                _stale = true;
            }
        });
    }

    /**
     * Whether a row of the action has a star: the action is registered and a favorite can keep it.
     */
    bool FavoriteStars::canKeep(const std::string& action) const
    {
        const auto found = _registry.find(action);
        return found && actions::canFavorite(*found);
    }

    /**
     * Whether the star of a row is filled: a favorite has exactly the parameters it runs with now.
     */
    bool FavoriteStars::isKept(const RowFavorite& favorite)
    {
        return placeOf(favorite).has_value();
    }

    /**
     * A press on a row's star: removes the favorite of its parameters where there is one, else keeps them, with the time
     * it was first kept where the row has it. Answers the run's result, whose message the help line tells.
     */
    actions::ActionResult FavoriteStars::toggle(const RowFavorite& favorite)
    {
        if (const auto place = placeOf(favorite)) {
            return _registry.run(favorites::REMOVE_FAVORITE, { { "favorite", static_cast<int>(*place) + 1 } });
        }
        return _registry.run(favorites::ADD_FAVORITE,
            { { "action", favorite.action }, { "params", favorites::paramsText(favorite.params) }, { "name", favorite.name }, { "kept", favorite.kept } });
    }

    /**
     * The place of the favorite with the row's parameters, as a favorite keeps them (the defaults filled in, a switch's
     * `on` left out), the favorites read again first where they are stale. Parameters the registry cannot fill, as of an
     * action no longer registered, are matched as given, so Favorites' star still removes that favorite.
     */
    std::optional<std::size_t> FavoriteStars::placeOf(const RowFavorite& favorite)
    {
        if (_stale) {
            _favorites = _read ? _read() : favorites::FavoritesRead();
            _stale = false;
        }
        const auto params = _registry.favoriteParams(favorite.action, favorite.params);
        const auto values = std::get_if<actions::ParamValues>(&params);
        return favorites::findFavorite(_favorites.favorites, favorite.action, values ? *values : favorite.params);
    }

    /**
     * Sets the stars every row asks, once at load; none, as in a test that gives none, draws a hollow star that does nothing.
     */
    void setFavoriteStars(FavoriteStars* stars)
    {
        g_stars = stars;
    }

    FavoriteStars* favoriteStars()
    {
        return g_stars;
    }

    /**
     * A row's favorite where its slot has a star, as a favorite can keep its action; null where it has none (a Remove, a
     * destructive action). Without the stars every row has one, hollow, so a test draws the slot as the design has it.
     */
    const RowFavorite* starOf(const RowFavorite& favorite)
    {
        return !g_stars || g_stars->canKeep(favorite.action) ? &favorite : nullptr;
    }
}
