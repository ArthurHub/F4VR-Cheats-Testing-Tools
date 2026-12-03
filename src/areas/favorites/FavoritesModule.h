#pragma once

#include "areas/AreaModule.h"

namespace cheats_tools::areas::favorites
{
    /**
     * Favorites, an area of one page: the favorites' own actions, and the check of a favorite's forms.
     */
    class FavoritesModule : public AreaModule
    {
    public:
        explicit FavoritesModule(const ModuleContext& context);
    };
}
