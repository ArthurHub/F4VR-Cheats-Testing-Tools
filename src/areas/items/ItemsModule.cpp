#include "ItemsModule.h"

#include "BulkActions.h"
#include "Config.h"
#include "ItemActions.h"
#include "ItemKits.h"
#include "ItemQueries.h"
#include "ItemScan.h"
#include "RemoveAll.h"
#include "tool/DevBenchTool.h"

namespace cheats_tools::areas::items
{
    /**
     * Registers the area's actions, and makes the Browser's and Bulk adds' views over the game. A Browser's Add tells its
     * result in the help line; a bulk add's row runs through the panel, so Remove every item asks first.
     */
    ItemsModule::ItemsModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerItemActions(context.registry);
        registerBulkActions(context.registry, std::filesystem::path(BASE_MOD_PATH) / KITS_FILE);
        registerRemoveAction(context.registry);
        _browserView = std::make_shared<ItemBrowserView>(ItemBrowserHost{ .index =
                                                                              [] {
                                                                                  return itemIndex();
                                                                              },
            .inventoryCount =
                [](const std::uint32_t formId) {
                    return inventoryCount(formId);
                },
            .add =
                [this](const actions::FormRef& item, const int count) {
                    auto result = _context.registry.run(ADD, { { "item", item }, { "count", count } });
                    _context.panel.showResult(ADD, result);
                    return result;
                },
            .addEach =
                [this](const std::string& source, const std::string& type, const std::string& query, const int count) {
                    auto result = _context.registry.run(ADD_EACH, { { "source", source }, { "type", type }, { "query", query }, { "count", count } });
                    _context.panel.showResult(ADD_EACH, result);
                    return result;
                },
            // a session override of the config's [Items] key, never written to the file, which Mods Config shows as one:
            // set only while it differs from the file's value, so it is cleared first, which loads the file's value
            .setOption =
                [](const BrowserOption option, const bool on) {
                    const bool obtainable = option == BrowserOption::ObtainableOnly;
                    const auto key = obtainable ? "bObtainableOnly" : "bCollapseSameNames";
                    const auto owner = std::string(Version::PROJECT);
                    g_config.clearConfigOverride(owner, "Items", key);
                    if ((obtainable ? g_config.obtainableOnly : g_config.collapseSameNames) == on) {
                        return;
                    }
                    if (const auto set = g_config.setConfigOverride(owner, "Items", key, on); !set) {
                        logger::warn("Items: the browser's option {} was not set: {}", key, set.error());
                    }
                } });
        _bulkAddsView = std::make_shared<BulkAddsView>(BulkAddsHost{ .kits =
                                                                         [] {
                                                                             return readKits(std::filesystem::path(BASE_MOD_PATH) / KITS_FILE);
                                                                         },
            .run =
                [this](const std::string& actionId, const actions::ParamValues& params, ui::RowResultHandler onResult) {
                    _context.panel.runRow(actionId, params, std::move(onResult));
                } });
    }

    /**
     * Items: Browser, then Bulk adds.
     */
    ui::Area ItemsModule::panelArea() const
    {
        return { .id = "items", .pages = { { .id = "browser", .view = _browserView }, { .id = "bulk", .view = _bulkAddsView } } };
    }

    /**
     * The items queries: the load order's items as the browser lists them, and the player's inventory with what Remove every item keeps.
     */
    void ItemsModule::addQueries(tool::DevBenchTool& tool)
    {
        const ItemQueriesHost host{ .index =
                                        [] {
                                            return itemIndex();
                                        },
            .inventoryCount =
                [](const std::uint32_t formId) {
                    return inventoryCount(formId);
                },
            .keywords =
                [](const std::uint32_t formId) {
                    const auto form = RE::TESForm::GetFormByID(formId);
                    return form ? keywordIds(*form) : std::vector<std::string>();
                },
            .armor =
                [](const std::uint32_t formId) {
                    const auto form = RE::TESForm::GetFormByID(formId);
                    return form ? ArmorFacts{ .slots = bipedSlots(*form), .race = armorRace(*form) } : ArmorFacts();
                },
            .inventory =
                [] {
                    return playerStacks();
                } };
        tool.addQuery({ .name = "items",
            .summary = "items finds the load order's items, to add one with run items.add",
            .description = "the load order's items, as the item browser lists them (read on the first call): those of a source and a type whose names "
                           "match a query, in name order. Answers total (how many match) and items, each its name, plugin and localId (the form "
                           "items.add takes), type, groups, and have (how many the player has)",
            .arguments = { { "query", { { "type", "string" }, { "description", "items: words that each start a word of the name; none lists every item" } } },
                { "source", { { "type", "string" }, { "description", "items: all (the default), or a plugin's file name" } } },
                { "type",
                    { { "type", "string" },
                        { "description", "items: all (the default), a type (weapons, armor, ammo, aid, books, misc, keys) or a group (weapons.energy, aid.chems, ...)" } } },
                { "limit", { { "type", "integer" }, { "description", "items: the most to list, 50 by default, up to 500" } } },
                { "keywords", { { "type", "boolean" }, { "description", "items: true adds each item's keywords' editor IDs" } } },
                { "slots", { { "type", "boolean" }, { "description", "items: true adds each armor's biped slots (30 to 61) and race (its name and form ID)" } } } },
            .handler = [host](const nlohmann::json& args) {
                return itemsQuery(host, args);
            } });
        tool.addQuery({ .name = "inventory",
            .summary = "inventory lists the player's stacks and what Remove every item keeps",
            .description = "every stack of the player's inventory, in its order: name, plugin and localId (the form items.add takes), type (the record's), "
                           "count, worn, and keep: why Remove every item (items.removeAll) keeps it (pipBoy, quest, notPlayable, holotape, powerArmor), null where it "
                           "removes it; with the stacks and items it would remove and keep",
            .handler = [host](const nlohmann::json&) {
                return inventoryQuery(host);
            } });
    }

    /**
     * The items may be read from now on.
     */
    void ItemsModule::onGameDataLoaded()
    {
        setGameDataLoaded();
    }

    /**
     * Reads the items, so the search finds them.
     */
    void ItemsModule::onPanelOpened()
    {
        itemIndex();
    }
}
