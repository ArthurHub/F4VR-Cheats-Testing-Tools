#include "Bookmarks.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <format>
#include <numeric>

#include "search/Search.h"

namespace cheats_tools::navigation
{
    /**
     * A bookmark's name as typed: without control characters and the spaces at its ends, cut at
     * BOOKMARK_NAME_MAX_LENGTH UTF-8 characters. Empty when nothing is left.
     */
    std::string cleanBookmarkName(const std::string_view name)
    {
        std::string clean;
        clean.reserve(name.size());
        std::size_t characters = 0;
        for (const char c : name) {
            const auto byte = static_cast<unsigned char>(c);
            if (byte < 0x20 || byte == 0x7F) {
                continue;
            }
            // a byte that is not a UTF-8 continuation starts a character
            if ((byte & 0xC0) != 0x80 && ++characters > BOOKMARK_NAME_MAX_LENGTH) {
                break;
            }
            clean.push_back(c);
        }
        const auto first = clean.find_first_not_of(' ');
        if (first == std::string::npos) {
            return {};
        }
        return clean.substr(first, clean.find_last_not_of(' ') - first + 1);
    }

    /**
     * Whether two names are one bookmark's, as the search folds them: case and accents ignored, and each separator a
     * space.
     */
    bool sameBookmarkName(const std::string_view a, const std::string_view b)
    {
        return search::FoldedName(a).text() == search::FoldedName(b).text();
    }

    /**
     * The place of the bookmark of a name among the bookmarks, as sameBookmarkName compares names.
     */
    std::optional<std::size_t> findBookmark(const std::vector<Bookmark>& bookmarks, const std::string_view name)
    {
        const auto found = std::ranges::find_if(bookmarks, [name](const Bookmark& bookmark) {
            return sameBookmarkName(bookmark.name, name);
        });
        return found == bookmarks.end() ? std::nullopt : std::optional(static_cast<std::size_t>(found - bookmarks.begin()));
    }

    /**
     * A name no bookmark has: the name itself where it is free, else the name with " 2", " 3" and on, the first free.
     */
    std::string uniqueBookmarkName(const std::vector<Bookmark>& bookmarks, const std::string_view name)
    {
        std::string unique(name);
        for (int number = 2; findBookmark(bookmarks, unique); ++number) {
            unique = std::format("{} {}", name, number);
        }
        return unique;
    }

    /**
     * The name of a bookmark saved with none: its place, the computer's date as the strings shorten it, and its time,
     * "Corvega Assembly Plant - 28 Nov 09:41", so the same place another day has a name of its own.
     */
    std::string placeTimeName(const std::string_view place, const std::string_view date, const int hour, const int minute)
    {
        return std::format("{} - {} {:02}:{:02}", place, date, hour, minute);
    }

    /**
     * The places of the bookmarks, the newest first by when they were saved; those saved at once keep the file's order.
     */
    std::vector<std::size_t> newestFirst(const std::vector<Bookmark>& bookmarks)
    {
        std::vector<std::size_t> places(bookmarks.size());
        std::iota(places.begin(), places.end(), std::size_t{ 0 });
        std::ranges::stable_sort(places, [&bookmarks](const std::size_t a, const std::size_t b) {
            return bookmarks[a].saved > bookmarks[b].saved;
        });
        return places;
    }

    /**
     * The point of the compass nearest a heading in degrees from the north, clockwise: one of COMPASS_POINTS.
     */
    std::string_view compassPoint(const float heading)
    {
        const auto turned = std::fmod(std::fmod(heading, 360.0f) + 360.0f, 360.0f);
        const auto point = static_cast<std::size_t>(std::lround(turned / 45.0f)) % COMPASS_POINTS.size();
        return COMPASS_POINTS[point];
    }

    /**
     * A local time as a bookmark's `saved` keeps it, `2026-11-28T09:41:05`, which sorts as the times do.
     */
    std::string savedText(const SavedTime& time)
    {
        return std::format("{:04}-{:02}-{:02}T{:02}:{:02}:{:02}", time.year, time.month, time.day, time.hour, time.minute, time.second);
    }

    /**
     * A bookmark's `saved` read back, `YYYY-MM-DDTHH:MM:SS` or without its seconds; none where it is not such a time.
     */
    std::optional<SavedTime> parseSaved(const std::string_view text)
    {
        const auto number = [text](const std::size_t at, const std::size_t digits) -> std::optional<int> {
            int value = 0;
            if (at + digits > text.size() || std::from_chars(text.data() + at, text.data() + at + digits, value).ptr != text.data() + at + digits) {
                return std::nullopt;
            }
            return value;
        };
        if (text.size() < 16 || text[4] != '-' || text[7] != '-' || (text[10] != 'T' && text[10] != ' ') || text[13] != ':') {
            return std::nullopt;
        }
        const auto year = number(0, 4);
        const auto month = number(5, 2);
        const auto day = number(8, 2);
        const auto hour = number(11, 2);
        const auto minute = number(14, 2);
        const auto second = text.size() >= 19 && text[16] == ':' ? number(17, 2) : std::optional(0);
        if (!year || !month || !day || !hour || !minute || !second || *month < 1 || *month > 12 || *day < 1 || *day > 31 || *hour > 23 || *minute > 59 || *second > 59) {
            return std::nullopt;
        }
        return SavedTime{ .year = *year, .month = *month, .day = *day, .hour = *hour, .minute = *minute, .second = *second };
    }
}
