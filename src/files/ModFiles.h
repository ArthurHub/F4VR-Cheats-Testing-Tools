#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

// Plain std: no PCH, F4SE or CommonLibF4, so the unit tests compile it by itself.

namespace cheats_tools::files
{
    /**
     * What a read of one of the mod's files gave: its text, empty where the file is missing; what went wrong where it
     * cannot be read; and whether the defaults were written to it first.
     */
    struct FileRead
    {
        std::string text;
        std::string error;
        bool wroteDefaults = false;
    };

    FileRead readModFile(const std::filesystem::path& file, std::optional<std::string_view> defaults = std::nullopt);
    std::string writeModFile(const std::filesystem::path& file, std::string_view text);
}
