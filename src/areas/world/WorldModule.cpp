#include "WorldModule.h"

#include "DifficultyActions.h"
#include "WeatherActions.h"
#include "WorldActions.h"

namespace cheats_tools::areas::world
{
    /**
     * Registers the area's actions, and makes Weather's view over the game.
     */
    WorldModule::WorldModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerWorldActions(context.registry);
        registerWeatherActions(context.registry);
        registerDifficultyActions(context.registry, context.tracker.settings());
        _weatherView = std::make_shared<WeatherView>(WeatherHost{ .list =
                                                                      [] {
                                                                          return weatherList();
                                                                      },
            .now =
                [] {
                    return weatherNow();
                },
            .held =
                [] {
                    return weatherHeld();
                },
            .hold =
                [this](const bool on) {
                    auto result = _context.registry.run(HOLD_WEATHER, { { "on", on } });
                    _context.panel.showResult(HOLD_WEATHER, result);
                    return result;
                },
            .set =
                [this](const cheats_tools::world::Weather& weather, const bool blend) {
                    auto result = _context.registry.run(SET_WEATHER,
                        { { "weather", actions::FormRef{ .plugin = weather.record.plugin, .localId = weather.record.localId } }, { "blend", blend } });
                    _context.panel.showResult(SET_WEATHER, result);
                    return result;
                } });
    }

    /**
     * World: Time, the date and time, then the time's flow; Weather, its view; and Difficulty last, its values with no
     * section, the difficulty's own damage under its row and the damage with the multipliers under theirs.
     */
    ui::Area WorldModule::panelArea() const
    {
        auto difficultyRow = valueRow(DIFFICULTY, "");
        difficultyRow.note = difficultyNote;
        // dealt before taken, as the notes say them
        auto takenRow = valueRow(DAMAGE_TAKEN, "");
        takenRow.note = damageNote;
        return { .id = "world",
            .pages = { { .id = "time",
                           .rows = { valueRow(HOUR, "date"),
                               valueRow(DAY, "date"),
                               valueRow(MONTH, "date"),
                               valueRow(YEAR, "date"),
                               switchRow(FREEZE_TIME, "flow"),
                               valueRow(TIMESCALE, "flow") } },
                { .id = "weather", .view = _weatherView },
                { .id = "difficulty", .rows = { std::move(difficultyRow), valueRow(DAMAGE_DEALT, ""), std::move(takenRow) } } } };
    }

    /**
     * The weathers may be read from now on.
     */
    void WorldModule::onGameDataLoaded()
    {
        setWeatherDataLoaded();
    }

    /**
     * Reads the weathers, so the search finds them.
     */
    void WorldModule::onPanelOpened()
    {
        weatherList();
    }

    /**
     * Freeze and Hold the weather are off after a load.
     */
    void WorldModule::onSessionLoaded()
    {
        world::onSessionLoaded();
        onWeatherSessionLoaded();
    }

    /**
     * The frozen time written back, and the held weather forced back where the climate changed it.
     */
    void WorldModule::onFrameUpdate()
    {
        world::onFrameUpdate();
        onWeatherFrameUpdate();
    }
}
