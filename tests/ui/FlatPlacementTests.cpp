#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

#include "ui/FlatPlacement.h"

using namespace cheats_tools::ui;
using Catch::Matchers::WithinAbs;

TEST_CASE("FlatPlacement: the scale draws VR's panel's height at two thirds of the screen's, times the text size")
{
    CHECK_THAT(flatPanelScale(1080, 1.0f), WithinAbs(1080.0f * 0.667f / 720.0f, 0.0001f));
    CHECK_THAT(flatPanelScale(2160, 1.5f), WithinAbs(2160.0f * 0.667f / 720.0f * 1.5f, 0.0001f));
    CHECK_THAT(flatPanelScale(0, 1.5f), WithinAbs(1.0f, 0.0001f));
}

TEST_CASE("FlatPlacement: the window is its shares of the screen, around its center")
{
    const auto window = flatPanelWindow(1920, 1080, { .width = 0.5f, .height = 0.6f, .centerX = 0.25f, .centerY = 0.5f, .textSize = 1.0f });
    CHECK_THAT(window.width, WithinAbs(960.0f, 0.01f));
    CHECK_THAT(window.height, WithinAbs(648.0f, 0.01f));
    CHECK_THAT(window.left, WithinAbs(0.0f, 0.01f));
    CHECK_THAT(window.top, WithinAbs(540.0f - 324.0f, 0.01f));
    CHECK_THAT(window.scale, WithinAbs(flatPanelScale(1080, 1.0f), 0.0001f));
}

TEST_CASE("FlatPlacement: the default window is centered, VR's panel's layout on 16:9")
{
    const auto window = flatPanelWindow(1920, 1080, {});
    CHECK_THAT(window.left + window.width * 0.5f, WithinAbs(960.0f, 0.01f));
    CHECK_THAT(window.top + window.height * 0.5f, WithinAbs(540.0f, 0.01f));
    // VR's panel is 24 by 15 units: within a pixel of its layout at the default shares
    CHECK(std::abs(window.width / window.scale - FLAT_PANEL_MIN_WIDTH) < 1.0f);
    CHECK(std::abs(window.height / window.scale - FLAT_PANEL_MIN_HEIGHT) < 1.0f);
}

TEST_CASE("FlatPlacement: the shares of a dragged window give it back, to three places")
{
    const auto shares = flatPanelShares(1920, 1080, 100.0f, 50.0f, 1000.0f, 700.0f);
    CHECK_THAT(shares.width, WithinAbs(0.521f, 0.0001f));
    CHECK_THAT(shares.height, WithinAbs(0.648f, 0.0001f));
    CHECK_THAT(shares.centerX, WithinAbs(0.313f, 0.0001f));
    CHECK_THAT(shares.centerY, WithinAbs(0.370f, 0.0001f));
    const auto window = flatPanelWindow(1920, 1080, shares);
    CHECK(std::abs(window.left - 100.0f) < 2.0f);
    CHECK(std::abs(window.top - 50.0f) < 2.0f);
    CHECK(std::abs(window.width - 1000.0f) < 2.0f);

    const auto none = flatPanelShares(0, 0, 100.0f, 50.0f, 1000.0f, 700.0f);
    CHECK_THAT(none.width, WithinAbs(FlatPanelShares{}.width, 0.0001f));
}

TEST_CASE("FlatPlacement: the badge is at the top right, its margin a share of the screen's height")
{
    const auto placement = flatBadgePlacement(1920, 1080, 300.0f, 1.5f);
    CHECK_THAT(placement.top, WithinAbs(1080.0f * 0.03f, 0.01f));
    CHECK_THAT(placement.left, WithinAbs(1920.0f - 1080.0f * 0.03f - 450.0f, 0.01f));
    CHECK_THAT(placement.scale, WithinAbs(1.5f, 0.0001f));
}
