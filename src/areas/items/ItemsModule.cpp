#include "ItemsModule.h"

#include "BulkActions.h"
#include "Config.h"
#include "ItemActions.h"
#include "ItemKits.h"
#include "RemoveAll.h"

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
