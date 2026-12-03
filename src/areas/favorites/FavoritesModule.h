#pragma once

#include <memory>

#include "FavoritesView.h"
#include "areas/AreaModule.h"

namespace cheats_tools::areas::favorites
{
    /**
     * Favorites, an area of one page: the favorites' own actions, the check of a favorite's forms, and its page's view.
     */
    class FavoritesModule : public AreaModule
    {
    public:
        explicit FavoritesModule(const ModuleContext& context);
        ui::Area panelArea() const override;
        void addQueries(tool::DevBenchTool& tool) override;

    private:
        // the page's view, which keeps its folds while the panel is closed
        std::shared_ptr<FavoritesView> _view;
    };
}
