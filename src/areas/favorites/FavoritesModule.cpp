#include "FavoritesModule.h"

#include "Config.h"
#include "FavoriteActions.h"
#include "favorites/FavoritesFile.h"

namespace cheats_tools::areas::favorites
{
    /**
     * Registers the favorites' actions and the form check, and makes the page's view over the favorites file, its rows
     * run through the panel as a row of a page is.
     */
    FavoritesModule::FavoritesModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerFavoriteActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / cheats_tools::favorites::FAVORITES_FILE);
        setFormCheck(context.registry);
        _view = std::make_shared<FavoritesView>(context.registry,
            FavoritesHost{ .read =
                               [] {
                                   return readFavoritesFile();
                               },
                .run =
                    [this](const std::string& actionId, const actions::ParamValues& params, ui::RowResultHandler onResult) {
                        _context.panel.runRow(actionId, params, std::move(onResult));
                    } });
    }

    /**
     * Favorites, the first area, of one page, its view.
     */
    ui::Area FavoritesModule::panelArea() const
    {
        return { .id = "favorites", .pages = { { .id = "favorites", .view = _view } }, .onePage = true };
    }
}
