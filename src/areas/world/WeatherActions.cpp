#include "WeatherActions.h"

#include <format>
#include <string>

#include "areas/GameForms.h"
#include "strings/Strings.h"

using cheats_tools::strings::g_strings;
using json = nlohmann::json;

namespace
{
    using namespace cheats_tools::actions;
    using namespace cheats_tools::areas::world;

    /**
     * Hold the weather while on: the weather held, forced back each frame the game's climate changes it. The sky's
     * override weather does not hold it: the game clears it in a few hours, as it does the console's fw with override.
     */
    struct Hold
    {
        bool on = false;
        RE::TESWeather* weather = nullptr;
    };

    Hold g_hold;

    /**
     * The sky while a game is loaded, null otherwise.
     */
    RE::Sky* loadedSky()
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        return player && player->loadedData ? RE::Sky::GetSingleton() : nullptr;
    }

    /**
     * A weather's name: its editor ID, as the game keeps weathers', else its plugin and form ID.
     */
    std::string weatherName(RE::TESWeather& weather)
    {
        if (const auto editorId = weather.GetFormEditorID(); editorId && editorId[0] != '\0') {
            return editorId;
        }
        const auto place = cheats_tools::areas::pluginOf(weather);
        return place ? std::format("{}:{:#x}", place->first, place->second) : std::format("{:08X}", weather.GetFormID());
    }

    json weatherJson(RE::TESWeather* weather)
    {
        if (!weather) {
            return nullptr;
        }
        json entry{ { "name", weatherName(*weather) }, { "formId", std::format("{:08X}", weather->GetFormID()) } };
        if (const auto place = cheats_tools::areas::pluginOf(*weather)) {
            entry["plugin"] = place->first;
            entry["localId"] = std::format("{:#x}", place->second);
        }
        return entry;
    }

    ActionResult noGame()
    {
        return ActionResult::refused(g_strings.get("world.noGame"));
    }

    ActionResult setWeather(const Params& params)
    {
        const auto sky = loadedSky();
        if (!sky) {
            return noGame();
        }
        const auto& ref = params.getForm("weather");
        const auto form = cheats_tools::areas::formOf(ref);
        const auto weather = form ? form->As<RE::TESWeather>() : nullptr;
        if (!weather) {
            return ActionResult::refused(g_strings.format("world.weather.notFound", ref.plugin, ref.localId));
        }
        const bool blend = params.getBool("blend");
        if (blend) {
            sky->SetWeather(weather, false, false);
        } else {
            sky->ForceWeather(weather, false);
        }
        // held, the weather set is held in place of the one before: blending in, it is the current weather at once
        if (g_hold.on) {
            g_hold.weather = weather;
        }
        const auto name = weatherName(*weather);
        logger::info("World: weather {} ({:08X}) {}{}", name, weather->GetFormID(), blend ? "blending in" : "set", g_hold.on ? ", held" : "");
        auto result = ActionResult::done(g_strings.format(blend ? "world.weather.blend" : "world.weather.set", name));
        result.data = { { "weather", name }, { "blend", blend } };
        return result;
    }

    /**
     * Holds the weather showing now, or lets the game's climate choose again from the weather it left.
     */
    ActionResult setHold(const bool on)
    {
        const auto sky = loadedSky();
        if (!sky) {
            return noGame();
        }
        if (on) {
            const auto weather = sky->currentWeather;
            if (!weather) {
                return ActionResult::refused(g_strings.get("world.weather.none"));
            }
            g_hold = { .on = true, .weather = weather };
            logger::info("World: weather {} ({:08X}) held", weatherName(*weather), weather->GetFormID());
        } else {
            g_hold = {};
            logger::info("World: weather released");
        }
        auto result = ActionResult::done(on ? g_strings.format("world.weather.held", weatherName(*g_hold.weather)) : g_strings.get("world.weather.released"));
        result.data = { { "on", on } };
        return result;
    }
}

namespace cheats_tools::areas::world
{
    /**
     * Registers the weather's actions: Set, at once (Sky::ForceWeather) or blended in from the weather now
     * (Sky::SetWeather, as Papyrus Weather.SetActive), persistent as the game's own weather; and Hold the weather,
     * temporary, the weather forced back each frame the game changes it (`onWeatherFrameUpdate`).
     */
    void registerWeatherActions(ActionRegistry& registry)
    {
        registry.add({ .id = SET_WEATHER,
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "weather", .type = ParamType::Form }, { .name = "blend", .type = ParamType::Bool, .defaultValue = false } },
            .run = setWeather });
        registry.add({ .id = HOLD_WEATHER,
            .actionClass = ActionClass::Temporary,
            .params = { { .name = "on", .type = ParamType::Bool } },
            .run =
                [](const Params& params) {
                    return setHold(params.getBool("on"));
                },
            .isOn =
                [] {
                    return g_hold.on;
                },
            .turnOff =
                [] {
                    return setHold(false);
                } });
    }

    /**
     * Each frame while the player is loaded: a held weather forced back where the game's climate changed it. A change
     * makes the new weather the current one as it starts to blend in, so it is taken back before it shows.
     */
    void onWeatherFrameUpdate()
    {
        if (!g_hold.on) {
            return;
        }
        const auto sky = loadedSky();
        if (sky && sky->currentWeather != g_hold.weather) {
            logger::debug("World: weather {} taken back to the held {}", sky->currentWeather ? weatherName(*sky->currentWeather) : "none", weatherName(*g_hold.weather));
            sky->ForceWeather(g_hold.weather, false);
        }
    }

    /**
     * On a new game and each save load: Hold the weather starts off.
     */
    void onWeatherSessionLoaded()
    {
        g_hold = {};
    }

    /**
     * The load order's weathers and the sky's, for devbench's `weathers`: each weather's name, plugin and form, its
     * raw data bytes, which hold its classification, and its fog data (its distances, day and night); the sky's current, last, default and override weathers, how far
     * the current one has come in, its flags, and what the mod holds.
     */
    json readWeathers(const json& args)
    {
        const auto dataHandler = RE::TESDataHandler::GetSingleton();
        if (!dataHandler) {
            return { { "loaded", false } };
        }
        const auto query = args.value("query", std::string());
        json weathers = json::array();
        for (const auto weather : dataHandler->GetFormArray<RE::TESWeather>()) {
            if (!weather) {
                continue;
            }
            auto entry = weatherJson(weather);
            if (!query.empty() && entry["name"].get<std::string>().find(query) == std::string::npos) {
                continue;
            }
            json data = json::array();
            for (const auto byte : weather->weatherData) {
                data.push_back(static_cast<int>(static_cast<std::uint8_t>(byte)));
            }
            entry["data"] = data;
            entry["fog"] = weather->fogData;
            entry["precipitation"] = weather->precipitationData != nullptr;
            entry["spells"] = weather->weatherSpellData[0].spell != nullptr || weather->weatherSpellData[1].spell != nullptr;
            weathers.push_back(std::move(entry));
        }
        json result{ { "loaded", true }, { "total", weathers.size() }, { "weathers", weathers } };
        if (const auto sky = loadedSky()) {
            result["sky"] = { { "current", weatherJson(sky->currentWeather) },
                { "last", weatherJson(sky->lastWeather) },
                { "default", weatherJson(sky->defaultWeather) },
                { "override", weatherJson(sky->overrideWeather) },
                { "currentPct", sky->currentWeatherPct },
                { "flags", std::format("{:08X}", sky->flags.underlying()) } };
        }
        result["held"] = g_hold.on ? weatherJson(g_hold.weather) : json();
        return result;
    }
}
