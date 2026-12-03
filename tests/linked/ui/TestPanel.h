#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string_view>

#include <catch2/catch_test_macros.hpp>
#include <imgui.h>
#include <imgui_internal.h>

#include "core/imgui/ImGuiFonts.h"
#include "core/imgui/controls/Targets.h"
#include "ui/Drawing.h"
#include "ui/Theme.h"
#include "ui/ToolPanel.h"

// The panel in frames of ImGui with no game and no renderer, as the framework's canvas has it in the game. Copied from
// Mods Config FO4 VR's test panel, with targets to find what to press.
namespace test_panel
{
    using namespace cheats_tools;

    constexpr float PANEL_WIDTH = theme::PANEL_WIDTH;
    constexpr float PANEL_HEIGHT = theme::PANEL_HEIGHT;
    constexpr float PANEL_BORDER = theme::BORDER_PANEL;
    constexpr float PANEL_RADIUS = theme::RADIUS_PANEL;
    constexpr float PANEL_PADDING = theme::PANEL_PADDING;
    constexpr float FONT_SIZE = theme::FONT_SIZE_BODY;
    constexpr float SUPERSAMPLE = 1.5f;

    // a pointer that is on nothing
    constexpr ImVec2 POINTER_AWAY(-1000.0f, -1000.0f);

    /**
     * An ImGui context set up as the framework sets its own up for a panel, with no renderer, and the controls in the
     * design system's theme with nothing held from another test.
     */
    struct PanelContext
    {
        PanelContext()
        {
            ImGui::CreateContext();
            auto& io = ImGui::GetIO();
            io.IniFilename = nullptr;
            io.LogFilename = nullptr;
            io.ConfigInputTrickleEventQueue = false;
            io.DisplaySize = ImVec2(PANEL_WIDTH, PANEL_HEIGHT);
            io.DisplayFramebufferScale = ImVec2(SUPERSAMPLE, SUPERSAMPLE);
            io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures;
            ImGui::StyleColorsDark();
            f4cf::imgui::internal::loadCanvasFont(FONT_SIZE);
            controls::get().setTheme(theme::designTheme());
            controls::get().applyImGuiStyle();
            controls::get().reset();
            controls::get().setThumbstickSide(0.0f);
            controls::get().endTextEdit();
            controls::targets().setRecording(true);
        }

        PanelContext(const PanelContext&) = delete;
        PanelContext& operator=(const PanelContext&) = delete;

        ~PanelContext()
        {
            controls::targets().setRecording(false);
            controls::get().reset();
            controls::get().endTextEdit();
            ImGui::DestroyContext();
        }
    };

    /**
     * What a renderer does with ImGui's texture requests, here with no renderer: a request is only marked done.
     */
    inline void answerTextureRequests()
    {
        for (ImTextureData* tex : ImGui::GetPlatformIO().Textures) {
            if (tex->Status == ImTextureStatus_WantCreate || tex->Status == ImTextureStatus_WantUpdates) {
                tex->SetTexID(static_cast<ImTextureID>(reinterpret_cast<std::uintptr_t>(tex)));
                tex->SetStatus(ImTextureStatus_OK);
            } else if (tex->Status == ImTextureStatus_WantDestroy && tex->UnusedFrames > 0) {
                tex->SetTexID(ImTextureID_Invalid);
                tex->SetStatus(ImTextureStatus_Destroyed);
            }
        }
    }

    /**
     * One frame of the panel in a window as the framework's canvas makes it: the content inside the panel's border and
     * padding. The pointer is where the ray is on the panel, pressed while the trigger is held.
     */
    inline void drawFrame(ui::ToolPanel& panel, const ImVec2 pointer, const bool pressed = false)
    {
        constexpr auto WINDOW_FLAGS = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse |
                                      ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoBackground |
                                      ImGuiWindowFlags_NoScrollbar;
        constexpr float HALF_BORDER = PANEL_BORDER * 0.5f;
        constexpr float FRINGE_SCALE = 1.0f / SUPERSAMPLE;

        auto& io = ImGui::GetIO();
        io.DeltaTime = 1.0f / 90.0f;
        io.AddMousePosEvent(pointer.x, pointer.y);
        io.AddMouseButtonEvent(ImGuiMouseButton_Left, pressed);
        ImGui::NewFrame();
        controls::get().beginFrame(io.DeltaTime);
        controls::targets().beginFrame();

        const ImVec2 windowMin(HALF_BORDER, HALF_BORDER);
        const ImVec2 windowMax(PANEL_WIDTH - HALF_BORDER, PANEL_HEIGHT - HALF_BORDER);
        ImGui::SetNextWindowPos(windowMin);
        ImGui::SetNextWindowSize(ImVec2(PANEL_WIDTH - PANEL_BORDER, PANEL_HEIGHT - PANEL_BORDER));
        ImGui::PushStyleColor(ImGuiCol_Text, theme::color::GREEN);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
        ImGui::Begin("Panel", nullptr, WINDOW_FLAGS);
        ImGui::PopStyleVar(2);

        // the panel's glass and its border, which the framework's panel draws behind its canvas
        auto* drawList = ImGui::GetWindowDrawList();
        drawList->_FringeScale = FRINGE_SCALE;
        drawList->AddRectFilled(windowMin, windowMax, theme::color::GLASS, PANEL_RADIUS - HALF_BORDER);
        drawList->AddRect(windowMin, windowMax, theme::color::GREEN, PANEL_RADIUS - HALF_BORDER, PANEL_BORDER);

        ImGui::SetCursorPos(ImVec2(PANEL_PADDING + HALF_BORDER, PANEL_PADDING + HALF_BORDER));
        const ImVec2 contentSize(PANEL_WIDTH - (PANEL_PADDING + PANEL_BORDER) * 2.0f, PANEL_HEIGHT - (PANEL_PADDING + PANEL_BORDER) * 2.0f);
        if (ImGui::BeginChild("content", contentSize, ImGuiChildFlags_None, ImGuiWindowFlags_NoBackground)) {
            ImGui::GetWindowDrawList()->_FringeScale = FRINGE_SCALE;
            ImGui::BeginGroup();
            controls::targets().beginCanvas(ImVec2(0.0f, 0.0f));
            panel.draw();
            ImGui::EndGroup();
        }
        ImGui::EndChild();
        ImGui::End();
        ImGui::PopStyleColor();
        controls::get().endFrame();
        ImGui::Render();
        answerTextureRequests();

        // ImGui only counts a user error in a Release build, and shows it in a tooltip of the next frame
        CHECK(GImGui->ErrorCountCurrentFrame == 0);
    }

    inline void drawFrames(ui::ToolPanel& panel, const int count)
    {
        for (int i = 0; i < count; ++i) {
            drawFrame(panel, POINTER_AWAY);
        }
    }

    /**
     * The middle of a target the last frame drew, by its kind and key, as devbench finds what to press.
     */
    inline std::optional<ImVec2> targetAt(const std::string_view kind, const std::string_view key)
    {
        for (const auto& target : controls::targets().targets()) {
            if (target.kind == kind && target.key == key) {
                return target.rect.GetCenter();
            }
        }
        return std::nullopt;
    }

    /**
     * A press on a target the last frame drew. Returns whether it acted in one of its frames.
     */
    inline bool pressTarget(ui::ToolPanel& panel, const std::string_view kind, const std::string_view key)
    {
        const auto at = targetAt(kind, key);
        REQUIRE(at.has_value());
        bool acted = false;
        for (const bool pressed : { false, false, true, false, false }) {
            drawFrame(panel, *at, pressed);
            acted = acted || panel.pressActed();
        }
        return acted;
    }

    /**
     * The ray on a target the last frame drew, for the frames ImGui needs to find what it is on.
     */
    inline void pointAt(ui::ToolPanel& panel, const std::string_view kind, const std::string_view key)
    {
        const auto at = targetAt(kind, key);
        REQUIRE(at.has_value());
        for (int i = 0; i < 3; ++i) {
            drawFrame(panel, *at);
        }
    }
}
