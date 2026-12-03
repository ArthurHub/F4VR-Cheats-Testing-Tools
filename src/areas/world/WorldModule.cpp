#include "WorldModule.h"

#include "DifficultyActions.h"
#include "WeatherActions.h"
#include "WorldActions.h"
#include "tool/DevBenchTool.h"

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
     * The world queries: the calendar and the difficulty, and the weathers.
     */
    void WorldModule::addQueries(tool::DevBenchTool& tool)
    {
        tool.addQuery({ .name = "world",
            .summary = "world reads the date, time and timescale, set with run world.hour, world.day, world.month, world.year and world.timescale, the time of day frozen with run "
                       "world.freezeTime, and the difficulty with run world.difficulty, world.damageTaken and world.damageDealt",
            .description = "the game's calendar at once: hour (0 to 24), clock, day, month (1 to 12), year (2287), date, daysPassed (the days the "
                           "game's timers count), timescale, frozen (the hour and daysPassed Freeze the time of day holds, null while off), and "
                           "difficulty: level (0 Very Easy to 4 Very Hard, 5 Survival, 6 True Survival), name, survival, damageTaken and "
                           "damageDealt (multipliers, times the difficulty's own) and settings (each damage setting now and the game's)",
            .handler = [](const nlohmann::json&) {
                return readWorld();
            } });
        tool.addQuery({ .name = "weathers",
            .summary = "weathers lists the load order's weathers, set with run world.setWeather",
            .description = "the load order's weathers, set with run world.setWeather and held with run world.holdWeather: total and weathers, "
                           "each its name (editor ID), formId, plugin and localId (the form world.setWeather takes), kind (its section of World » Weather: "
                           "clear, rain, fog, storm, cloudy, other), data (its raw data bytes, the classification "
                           "flags in byte 11: 1 pleasant, 2 cloudy, 4 rainy, 8 snow), fog (its raw fog data: the distances, day and night), "
                           "precipitation and spells (whether it has them); sky: the current, last, default and override weathers, currentPct "
                           "(how far the current one has blended in, 0 to 1) and flags; held: the weather the mod holds, null for none; kinds: how many "
                           "weathers each kind has",
            .arguments = { { "query", { { "type", "string" }, { "description", "weathers: a part of the editor ID, case as written; none lists every weather" } } } },
            .handler = [](const nlohmann::json& args) {
                return readWeathers(args);
            } });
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
