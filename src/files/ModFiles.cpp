#include "ModFiles.h"

#include <format>
#include <fstream>
#include <sstream>

namespace cheats_tools::files
{
    /**
     * Reads one of the mod's files whole. Where it is missing, the defaults given are written to it first, as on the
     * first run (a write that fails leaves the file missing, so the read says it cannot be read), and with none it reads
     * as empty text. A file that exists but cannot be read gives an error naming the file, as the help line shows it.
     */
    FileRead readModFile(const std::filesystem::path& file, const std::optional<std::string_view> defaults)
    {
        FileRead read;
        std::error_code error;
        if (!std::filesystem::exists(file, error)) {
            if (!defaults) {
                return read;
            }
            std::filesystem::create_directories(file.parent_path(), error);
            std::ofstream(file, std::ios::binary) << *defaults;
            read.wroteDefaults = std::filesystem::exists(file, error);
        }
        std::ifstream stream(file, std::ios::binary);
        if (!stream) {
            read.error = std::format("{} cannot be read", file.filename().string());
            read.wroteDefaults = false;
            return read;
        }
        std::stringstream text;
        text << stream.rdbuf();
        read.text = text.str();
        return read;
    }

    /**
     * Writes one of the mod's files whole: to a file beside it, renamed over it once written, so a write cut short
     * leaves the file as it was. Returns what went wrong, naming the file, empty where it was written.
     */
    std::string writeModFile(const std::filesystem::path& file, const std::string_view text)
    {
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        auto temporary = file;
        temporary += ".tmp";
        {
            std::ofstream stream(temporary, std::ios::binary | std::ios::trunc);
            stream << text;
            if (!stream.flush()) {
                return std::format("{} cannot be written", temporary.filename().string());
            }
        }
        std::filesystem::rename(temporary, file, error);
        if (error) {
            std::filesystem::remove(temporary, error);
            return std::format("{} cannot be replaced", file.filename().string());
        }
        return {};
    }
}
