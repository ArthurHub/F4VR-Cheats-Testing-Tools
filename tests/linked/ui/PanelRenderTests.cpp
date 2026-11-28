#include <catch2/catch_test_macros.hpp>

#include <memory>
#include <string>

#include "TestPanel.h"
#include "TestRender.h"
#include "areas/items/ItemBrowserView.h"
#include "strings/EmbeddedStrings.h"

// The panel drawn without the game and saved as an image, to look at a change of the UI against the design system's
// previews before it is tried in the headset. They check nothing, so they are not run with the other tests. Run them
// by their tag:
//     CheatToolsVR_linked_tests "[.render]"
// Each says where its image is, a .bmp file in the build folder.

using namespace cheat_tools_vr;

namespace
{
    /**
     * Items » Browser as the design's preview has it: Fallout4.esm's weapons, the panel's other areas after it.
     */
    struct BrowserSetup
    {
        test_panel::PanelContext context;
        actions::ActionRegistry registry;
        actions::SessionTracker tracker{ registry };
        ui::ToolPanel panel{ registry, tracker };
        items::ItemIndex index{ { { .name = "Fallout4.esm", .index = 0 }, { .name = "DLCRobot.esm", .index = 1 } },
            { { .id = "weapons.ballistic", .type = items::ItemType::Weapon }, { .id = "weapons.energy", .type = items::ItemType::Weapon } },
            { { .formId = 0x00004822, .plugin = 0, .type = items::ItemType::Weapon, .groups = 1, .name = "10mm Pistol" },
                { .formId = 0x000DF42E, .plugin = 0, .type = items::ItemType::Weapon, .groups = 1, .name = "Combat Rifle" },
                { .formId = 0x0014831C, .plugin = 0, .type = items::ItemType::Weapon, .groups = 1, .name = "Combat Shotgun" },
                { .formId = 0x000D1EB0, .plugin = 0, .type = items::ItemType::Weapon, .groups = 1, .name = "Gauss Rifle" },
                { .formId = 0x0001DACF, .plugin = 0, .type = items::ItemType::Weapon, .groups = 2, .name = "Laser Musket" },
                { .formId = 0x0001F669, .plugin = 0, .type = items::ItemType::Weapon, .groups = 1, .name = "Minigun" },
                { .formId = 0x000E27BC, .plugin = 0, .type = items::ItemType::Weapon, .groups = 2, .name = "Gatling Laser" },
                { .formId = 0x00023736, .plugin = 0, .type = items::ItemType::Aid, .name = "Stimpak" },
                { .formId = 0x01000800, .plugin = 1, .type = items::ItemType::Weapon, .groups = 2, .name = "Tesla Rifle" } } };
        std::shared_ptr<areas::items::ItemBrowserView> view;

        BrowserSetup()
        {
            strings::loadEmbeddedStrings();
            view = std::make_shared<areas::items::ItemBrowserView>(areas::items::ItemBrowserHost{ .index =
                                                                                                      [this] {
                                                                                                          return &index;
                                                                                                      },
                .inventoryCount =
                    [](std::uint32_t) {
                        return 0;
                    },
                .add =
                    [](const actions::FormRef&, int) {
                        return actions::ActionResult::done("Added 1 10mm Pistol, with 60 10mm Round. You have 1.");
                    } });
            panel.setAreas({ { .id = "items", .pages = { { .id = "browser", .view = view } } }, { .id = "developer", .pages = { { .id = "session" }, { .id = "console" } } } });
            panel.openPage(0, 0);
            view->setSource(*index.sourceById("Fallout4.esm"));
            view->setFilter(*index.filterById("weapons"));
            test_panel::drawFrames(panel, 3);
        }
    };
}

TEST_CASE("Panel render: Items » Browser, the ray on a row", "[.render]")
{
    BrowserSetup setup;
    const auto at = test_panel::targetAt("row", "Fallout4.esm:0xD1EB0");
    REQUIRE(at);
    for (int frame = 0; frame < 3; ++frame) {
        test_panel::drawFrame(setup.panel, *at);
    }
    WARN("Saved " << test_render::saveRender("items-browser"));
}

TEST_CASE("Panel render: Items » Browser, the Type list open", "[.render]")
{
    BrowserSetup setup;
    test_panel::pressTarget(setup.panel, "row", "items.type");
    test_panel::drawFrames(setup.panel, 2);
    WARN("Saved " << test_render::saveRender("items-browser-type-list"));
}

TEST_CASE("Panel render: Items » Browser, the From list open", "[.render]")
{
    BrowserSetup setup;
    test_panel::pressTarget(setup.panel, "row", "items.from");
    test_panel::drawFrames(setup.panel, 2);
    WARN("Saved " << test_render::saveRender("items-browser-from-list"));
}

TEST_CASE("Panel render: Items » Browser by group, one section folded, the ray on Each of the n listed", "[.render]")
{
    BrowserSetup setup;
    test_panel::pressTarget(setup.panel, "row", "section:weapons.ballistic");
    const auto at = test_panel::targetAt("row", "items.each");
    REQUIRE(at);
    for (int frame = 0; frame < 3; ++frame) {
        test_panel::drawFrame(setup.panel, *at);
    }
    WARN("Saved " << test_render::saveRender("items-browser-folded"));
}
