#pragma once

#include <memory>

#include "WeatherView.h"
#include "areas/AreaModule.h"

namespace cheats_tools::areas::world
{
    /**
     * World: the date and time, the weather and the difficulty, their pages, Weather's view, and the weathers, read once
     * the game's data is loaded.
     */
    class WorldModule : public AreaModule
    {
    public:
        explicit WorldModule(const ModuleContext& context);
        ui::Area panelArea() const override;
        void addQueries(tool::DevBenchTool& tool) override;
        void onGameDataLoaded() override;
        void onPanelOpened() override;
        void onSessionLoaded() override;
        void onFrameUpdate() override;

    private:
        // Weather's view, which keeps its folds and Blend in while the panel is closed
        std::shared_ptr<WeatherView> _weatherView;
    };
}
