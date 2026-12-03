#pragma once

#include <functional>
#include <optional>
#include <string>

#include "actions/ActionRegistry.h"
#include "favorites/Favorites.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::ui
{
    /**
     * What a row's star keeps: the action and the parameters the row runs it with now (the amount, Spawn as, Blend in),
     * a name of the row's own where the action's describe would not give it (a console shortcut's), and on Favorites
     * when the favorite was first kept, which puts it back in its place.
     */
    struct RowFavorite
    {
        std::string action;
        actions::ParamValues params;
        std::string name;
        std::string kept;
    };

    /**
     * The stars of the rows: whether a row's star is filled, a favorite having exactly its parameters now, and a press
     * that keeps it or removes that favorite, through `favorites.add` and `favorites.remove` as any run. The favorites
     * are read again on the first ask after one of those actions runs, from anywhere, or after `refresh`, as a page is
     * shown, so a hand edit of the file shows.
     */
    class FavoriteStars
    {
    public:
        using Read = std::function<favorites::FavoritesRead()>;

        FavoriteStars(actions::ActionRegistry& registry, Read read);

        [[nodiscard]] bool canKeep(const std::string& action) const;
        [[nodiscard]] bool isKept(const RowFavorite& favorite);
        actions::ActionResult toggle(const RowFavorite& favorite);

        void refresh()
        {
            _stale = true;
        }

    private:
        [[nodiscard]] std::optional<std::size_t> placeOf(const RowFavorite& favorite);

        actions::ActionRegistry& _registry;
        Read _read;
        favorites::FavoritesRead _favorites;
        bool _stale = true;
    };

    void setFavoriteStars(FavoriteStars* stars);
    FavoriteStars* favoriteStars();
    const RowFavorite* starOf(const RowFavorite& favorite);
}
