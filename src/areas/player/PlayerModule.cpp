#include "PlayerModule.h"

#include "PerkActions.h"
#include "PlayerActions.h"
#include "tool/DevBenchTool.h"

namespace cheats_tools::areas::player
{
    /**
     * Registers the area's actions, and makes Perks' view over the game.
     */
    PlayerModule::PlayerModule(const ModuleContext& context)
        : AreaModule(context)
    {
        registerPlayerActions(context.registry, context.tracker.settings());
        registerPerkActions(context.registry);
        _perksView = std::make_shared<PerksView>(PerksHost{ .chart =
                                                                [] {
                                                                    return perkChart();
                                                                },
            .rank =
                [](const cheats_tools::player::Perk& perk) {
                    return perkRank(perk);
                },
            // a rank set tells nothing when done, as a value row's change: the row shows it
            .run =
                [this](const std::string& actionId, const actions::ParamValues& params, ui::RowResultHandler onResult) {
                    _context.panel.runValue(actionId, params, std::move(onResult));
                },
            .rankText =
                [](const std::uint32_t formId) {
                    return perkRankText(formId);
                } });
    }

    /**
     * Player: Cheats, the cheats' switches in the design's sections; Character, the player's values in theirs; then
     * Perks, its view.
     */
    ui::Area PlayerModule::panelArea() const
    {
        std::vector<ui::PageRow> characterRows{ ui::PageRow{ .actionId = HEALTH, .section = "condition" },
            ui::PageRow{ .actionId = AP, .section = "condition" },
            ui::PageRow{ .actionId = RADIATION, .section = "condition" },
            { .actionId = RESTORE, .section = "condition" },
            ui::PageRow{ .actionId = CARRY_WEIGHT_BONUS, .section = "movement" },
            ui::PageRow{ .actionId = SPEED, .section = "movement" },
            ui::PageRow{ .actionId = ANIMATION_SPEED, .section = "movement" },
            ui::PageRow{ .actionId = JUMP_HEIGHT, .section = "movement" } };
        for (const auto id : SPECIAL_IDS) {
            characterRows.push_back(ui::PageRow{ .actionId = id, .section = "special" });
        }
        characterRows.push_back(ui::PageRow{ .actionId = LEVEL, .section = "level" });
        characterRows.push_back({ .actionId = ADD_XP, .section = "level", .stops = { 100, 250, 500, 1000, 2500, 5000, 10000, 25000 } });
        characterRows.push_back({ .actionId = ADD_PERK_POINTS, .section = "level", .stops = { 1, 2, 3, 5, 10, 20 } });
        return { .id = "player",
            .pages = { { .id = "cheats",
                           .rows = { ui::PageRow{ .actionId = GOD_MODE, .section = "survival" },
                               ui::PageRow{ .actionId = IMMORTAL, .section = "survival" },
                               ui::PageRow{ .actionId = NO_RADIATION, .section = "survival" },
                               ui::PageRow{ .actionId = INFINITE_AMMO, .section = "ammo" },
                               ui::PageRow{ .actionId = NO_RELOAD, .section = "ammo" },
                               ui::PageRow{ .actionId = INFINITE_AP, .section = "ammo" },
                               ui::PageRow{ .actionId = NO_CLIP, .section = "movement" },
                               ui::PageRow{ .actionId = INFINITE_CARRY_WEIGHT, .section = "movement" },
                               ui::PageRow{ .actionId = NO_FALL_DAMAGE, .section = "movement" } } },
                { .id = "character", .rows = std::move(characterRows) },
                { .id = "perks", .view = _perksView } } };
    }

    /**
     * The player queries: every cheat and value, and the perk chart.
     */
    void PlayerModule::addQueries(tool::DevBenchTool& tool)
    {
        tool.addQuery({ .name = "player",
            .summary = "player reads every player cheat and value",
            .description = "every player cheat and value at once, as the game has them: cheats (each on or off), health, ap and rads (current, max, "
                           "base), carryWeight (total, bonus, baseSetting), speedMult and animationMult, jumpHeight and fallHeight (their game settings), "
                           "special (each stat), level, xp, perkPoints, survival, and heldSettings (each setting the mod "
                           "holds and its value from before)",
            .handler = [](const nlohmann::json&) {
                return readPlayer();
            } });
        tool.addQuery({ .name = "perks",
            .summary = "perks lists the perk chart, a rank set with run player.perkRank",
            .description = "the perk chart of the load order (read on the first call), in its order: Strength to Luck, then other. Answers total (how "
                           "many match), chart (how many perks it has) and perks, each its name, plugin and localId (the form player.perkRank takes), "
                           "special (its section), needs (the SPECIAL value its first rank needs), levels (each rank's), ranks, rank (the player's), and text (the game's text of "
                           "the next rank, the last at the top)",
            .arguments = { { "special", { { "type", "string" }, { "description", "perks: one section, a SPECIAL stat (strength ... luck) or other; none for every one" } } },
                { "query", { { "type", "string" }, { "description", "perks: words that each start a word of the name; none lists every perk" } } },
                { "records",
                    { { "type", "boolean" },
                        { "description",
                            "perks: true lists the perk records the chart is built from instead, every one, with formId, playable, hidden, level, next, special "
                            "and needs, to check a perk the chart leaves out" } } },
                { "limit", { { "type", "integer" }, { "description", "perks: the most to list, 50 by default, up to 500" } } } },
            .handler = [](const nlohmann::json& args) {
                return readPerks(args);
            } });
    }

    /**
     * The perk chart may be read from now on.
     */
    void PlayerModule::onGameDataLoaded()
    {
        setGameDataLoaded();
    }

    /**
     * Reads the perk chart, so the search finds its perks.
     */
    void PlayerModule::onPanelOpened()
    {
        perkChart();
    }

    /**
     * Every cheat is off, as a load starts without them.
     */
    void PlayerModule::onSessionLoaded()
    {
        player::onSessionLoaded();
    }

    /**
     * The cheats refilled each frame.
     */
    void PlayerModule::onFrameUpdate()
    {
        player::onFrameUpdate();
    }
}
