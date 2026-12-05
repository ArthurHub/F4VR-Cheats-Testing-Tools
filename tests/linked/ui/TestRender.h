#pragma once

#include <filesystem>
#include <string>

#include <imgui.h>

#include "ImGuiTestRender.h"

// The panel's frames saved as .bmp files for the render tests, which are looked at and check nothing, drawn by the
// framework's rasterizer.
namespace test_render
{
    /**
     * Saves the last frame ImGui rendered as an image by its name in the render tests' folder of the build. Returns the
     * path of its file.
     */
    inline std::string saveRender(const std::string& name)
    {
        const std::filesystem::path folder = CHEATS_TOOLS_TEST_OUTPUT_DIR;
        std::filesystem::create_directories(folder);
        const auto file = folder / (name + ".bmp");
        f4cf::test::saveBmp(file, f4cf::test::rasterize(*ImGui::GetDrawData()));
        return file.string();
    }
}
