#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "search/Search.h"

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::world
{
    /**
     * A weather's kind, a section of World » Weather in the design's order.
     */
    enum class WeatherKind : std::uint8_t
    {
        Clear,
        Rain,
        Fog,
        Storm,
        Cloudy,
        Other,
    };

    inline constexpr std::size_t KIND_COUNT = 6;

    // each kind's id, in the order of WeatherKind: its strings' keys ("weather.kind.rain")
    inline constexpr std::array<std::string_view, KIND_COUNT> KIND_IDS{ "clear", "rain", "fog", "storm", "cloudy", "other" };

    // the game's classification of a weather, the flags of byte 11 of its record's data
    inline constexpr std::uint8_t CLASS_PLEASANT = 0x01;
    inline constexpr std::uint8_t CLASS_CLOUDY = 0x02;
    inline constexpr std::uint8_t CLASS_RAINY = 0x04;

    // the farthest a weather's day fog may reach, in game units, for it to be a fog: the foggy weathers' end at 8,500 to
    // 14,000, the misty ones' at 38,000 and further, a clear one's at 100,000 and further
    inline constexpr float FOG_FAR_MAX = 15000.0f;

    /**
     * A weather record as the game's data gives it: its plugin and form ID within it, its runtime form ID, its editor
     * ID (empty where it has none), its classification flags, and how far its day fog reaches.
     */
    struct WeatherRecord
    {
        std::string plugin;
        std::uint32_t localId = 0;
        std::uint32_t formId = 0;
        std::string editorId;
        std::uint8_t classification = 0;
        float dayFogFar = 0.0f;
    };

    /**
     * A weather of the list: its record, the name it is shown and found by, and its kind.
     */
    struct Weather
    {
        WeatherRecord record;
        std::string name;
        WeatherKind kind = WeatherKind::Other;
    };

    WeatherKind kindOf(const WeatherRecord& record);
    std::string weatherName(const WeatherRecord& record);

    /**
     * The load order's weathers, by kind in the design's order, then by name, each found by the words of its name.
     */
    class WeatherList
    {
    public:
        explicit WeatherList(std::vector<WeatherRecord> records);

        [[nodiscard]] const std::vector<Weather>& weathers() const
        {
            return _weathers;
        }

        [[nodiscard]] std::vector<std::size_t> find(std::optional<WeatherKind> kind, const search::SearchQuery& query) const;
        [[nodiscard]] std::array<std::size_t, KIND_COUNT> counts() const;
        [[nodiscard]] std::optional<std::size_t> byForm(std::uint32_t formId) const;

    private:
        std::vector<Weather> _weathers;

        // each weather's name as words (search::identifierWords), folded once
        std::vector<search::FoldedName> _folded;
    };
}
