#include <catch2/catch_test_macros.hpp>

#include <string>
#include <vector>

#include "world/WeatherList.h"

using namespace cheats_tools;
using namespace cheats_tools::world;

namespace
{
    WeatherRecord record(const std::string& editorId, const std::uint8_t classification, const float dayFogFar, const std::uint32_t formId = 0)
    {
        return { .plugin = "Fallout4.esm", .localId = formId, .formId = formId, .editorId = editorId, .classification = classification, .dayFogFar = dayFogFar };
    }
}

TEST_CASE("WeatherList: a storm by its editor ID, whatever its flags and fog")
{
    CHECK(kindOf(record("CommonwealthGSRadstorm", 0x18, 50000.0f)) == WeatherKind::Storm);
    CHECK(kindOf(record("DLC03_RadStorm", 0x18, 7000.0f)) == WeatherKind::Storm);
    CHECK(kindOf(record("NAC_Thunderstorm", 0xD4, 90000.0f)) == WeatherKind::Storm);
}

TEST_CASE("WeatherList: a fog by its day fog's reach, up to the limit, before its flags")
{
    CHECK(kindOf(record("CommonwealthFoggy", CLASS_CLOUDY, 10000.0f)) == WeatherKind::Fog);
    CHECK(kindOf(record("CommonwealthGSFoggy", 0x08, 8500.0f)) == WeatherKind::Fog);
    CHECK(kindOf(record("Edge", CLASS_PLEASANT, FOG_FAR_MAX)) == WeatherKind::Fog);
    CHECK(kindOf(record("CommonwealthMisty", CLASS_CLOUDY, 80000.0f)) == WeatherKind::Cloudy);
    // a weather with no fog distance is not a fog
    CHECK(kindOf(record("NoFog", CLASS_PLEASANT, 0.0f)) == WeatherKind::Clear);
}

TEST_CASE("WeatherList: the game's flags, rainy before cloudy before pleasant, and Other for none or snow alone")
{
    CHECK(kindOf(record("CommonwealthMistyRainy", 0xC6, 38000.0f)) == WeatherKind::Rain);
    CHECK(kindOf(record("CommonwealthRain", 0xC4, 100000.0f)) == WeatherKind::Rain);
    CHECK(kindOf(record("CommonwealthOvercast", CLASS_CLOUDY, 150000.0f)) == WeatherKind::Cloudy);
    CHECK(kindOf(record("CommonwealthClear", CLASS_PLEASANT, 100000.0f)) == WeatherKind::Clear);
    CHECK(kindOf(record("Snowy", 0x08, 100000.0f)) == WeatherKind::Other);
    CHECK(kindOf(record("Nothing", 0x40, 100000.0f)) == WeatherKind::Other);
}

TEST_CASE("WeatherList: a weather is named by its editor ID, else by its plugin and form ID")
{
    CHECK(weatherName(record("CommonwealthClear", CLASS_PLEASANT, 100000.0f, 0x2B52A)) == "CommonwealthClear");
    CHECK(weatherName(record("", CLASS_PLEASANT, 100000.0f, 0x2B52A)) == "Fallout4.esm:0x2b52a");
}

TEST_CASE("WeatherList: by kind in the design's order, then by name ignoring case, with each kind's count")
{
    const WeatherList list({ record("rainB", CLASS_RAINY, 100000.0f, 1),
        record("ClearB", CLASS_PLEASANT, 100000.0f, 2),
        record("Storm", 0, 100000.0f, 3),
        record("clearA", CLASS_PLEASANT, 100000.0f, 4),
        record("RainA", CLASS_RAINY, 100000.0f, 5),
        record("Odd", 0, 100000.0f, 6) });

    std::vector<std::string> names;
    for (const auto& weather : list.weathers()) {
        names.push_back(weather.name);
    }
    CHECK(names == std::vector<std::string>{ "clearA", "ClearB", "RainA", "rainB", "Storm", "Odd" });
    CHECK(list.counts() == std::array<std::size_t, KIND_COUNT>{ 2, 2, 0, 1, 0, 1 });
}

TEST_CASE("WeatherList: found by kind and by the words of the editor ID, and by form")
{
    const WeatherList list({ record("CommonwealthGSRadstorm", 0x18, 50000.0f, 0x10),
        record("CommonwealthRain", CLASS_RAINY, 100000.0f, 0x20),
        record("CommonwealthClear", CLASS_PLEASANT, 100000.0f, 0x30) });

    CHECK(list.find(std::nullopt, search::SearchQuery()).size() == 3);
    const auto rad = list.find(std::nullopt, search::SearchQuery("rad"));
    REQUIRE(rad.size() == 1);
    CHECK(list.weathers()[rad[0]].name == "CommonwealthGSRadstorm");
    CHECK(list.find(WeatherKind::Rain, search::SearchQuery("commonwealth")).size() == 1);
    CHECK(list.find(WeatherKind::Fog, search::SearchQuery()).empty());

    const auto rain = list.byForm(0x20);
    REQUIRE(rain);
    CHECK(list.weathers()[*rain].name == "CommonwealthRain");
    CHECK_FALSE(list.byForm(0x99));
}
