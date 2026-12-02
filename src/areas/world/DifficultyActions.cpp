#include "DifficultyActions.h"

#include <algorithm>
#include <array>
#include <format>
#include <optional>
#include <string>

#include "areas/developer/SessionActions.h"
#include "common/CommonUtils.h"
#include "game/GameSettings.h"
#include "strings/Strings.h"

using cheats_tools::strings::g_strings;
using json = nlohmann::json;

namespace
{
    using namespace cheats_tools::actions;
    using namespace cheats_tools::areas::world;

    // the difficulties the panel sets, Very Easy to Very Hard; Survival (5) and True Survival (6) are the game's menu's
    constexpr int MAX_DIFFICULTY = 4;

    // the damage multipliers' range, a percentage of the game's
    constexpr float MAX_DAMAGE_PERCENT = 1000.0f;
    constexpr float GAME_PERCENT = 100.0f;

    // the damage multipliers' game settings, a prefix and a suffix per difficulty, Survival's last: the damage the
    // player takes is fDiffMultHPToPC<suffix>, the damage the player deals fDiffMultHPByPC<suffix>
    constexpr auto TAKEN_SETTING = "fDiffMultHPToPC";
    constexpr auto DEALT_SETTING = "fDiffMultHPByPC";
    constexpr std::array<const char*, 6> DIFFICULTY_SUFFIXES{ "VE", "E", "N", "H", "VH", "TSV" };

    // the session tracker's held settings, given at registration
    HeldSettings* g_settings = nullptr;

    RE::PlayerCharacter* loadedPlayer()
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        return player && player->loadedData ? player : nullptr;
    }

    int difficultyOf(RE::PlayerCharacter& player)
    {
        return static_cast<int>(player.GetDifficultyLevel());
    }

    /**
     * The suffix of a difficulty's damage settings: Survival and True Survival share TSV.
     */
    const char* suffixOf(const int difficulty)
    {
        return DIFFICULTY_SUFFIXES[static_cast<std::size_t>(std::clamp(difficulty, 0, static_cast<int>(DIFFICULTY_SUFFIXES.size()) - 1))];
    }

    std::string difficultyName(const int difficulty)
    {
        return g_strings.get(std::format("world.difficulty.{}", difficulty));
    }

    /**
     * A held setting's value before the mod changed it, else its value now: the game's, which a load puts back.
     */
    float gameValue(const std::string& name)
    {
        for (const auto& [held, original] : g_settings->held()) {
            if (held == name) {
                return std::get<float>(original);
            }
        }
        return cheats_tools::game::floatSetting(name.c_str());
    }

    /**
     * A damage multiplier now as a percentage of the game's, read from the current difficulty's setting.
     */
    float percentOf(const char* prefix, const int difficulty)
    {
        const auto name = std::string(prefix) + suffixOf(difficulty);
        const float game = gameValue(name);
        return common::fEqual(game, 0.0f) ? GAME_PERCENT : cheats_tools::game::floatSetting(name.c_str()) / game * GAME_PERCENT;
    }

    /**
     * Scales every difficulty's setting of a damage multiplier to a percentage of the game's, so a change of difficulty
     * keeps it; the game's 100% puts them back.
     */
    void scaleDamage(const char* prefix, const float percent)
    {
        for (const auto suffix : DIFFICULTY_SUFFIXES) {
            const auto name = std::string(prefix) + suffix;
            if (common::fEqual(percent, GAME_PERCENT)) {
                g_settings->putBack(name);
            } else if (!g_settings->hold(name, gameValue(name) * percent / GAME_PERCENT)) {
                logger::warn("World: no float setting {} to hold", name);
            }
        }
    }

    ActionResult noGame()
    {
        return ActionResult::refused(g_strings.get("world.noGame"));
    }

    ActionResult outOfRange(const std::string& id, const float min, const float max)
    {
        return ActionResult::refused(g_strings.format("world.value.range", g_strings.get("action." + id), min, max));
    }

    ActionResult setDifficulty(const Params& params)
    {
        const auto player = loadedPlayer();
        if (!player) {
            return noGame();
        }
        // Survival's difficulty is the game's own menu's, both into it and out of it
        if (cheats_tools::areas::developer::isSurvival()) {
            return ActionResult::refused(g_strings.get("world.difficulty.survival"));
        }
        const int value = params.getInt("value");
        if (value < 0 || value > MAX_DIFFICULTY) {
            return outOfRange(DIFFICULTY, 0.0f, static_cast<float>(MAX_DIFFICULTY));
        }
        // as the pause menu sets it as it closes
        player->SetDifficultyLevel(static_cast<RE::DIFFICULTY_LEVEL>(value), false, true);
        const int now = difficultyOf(*player);
        logger::info("World: difficulty set to {}, now {}", value, now);
        auto result = ActionResult::done(g_strings.format("world.difficulty.done", difficultyName(now)));
        result.data = { { "value", now } };
        return result;
    }

    /**
     * A damage multiplier's action: `value` a percentage of the game's, held in the session tracker's settings.
     */
    Action damageAction(const char* id, const char* prefix)
    {
        return { .id = id,
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "value", .type = ParamType::Float } },
            .run =
                [=](const Params& params) {
                    const auto player = loadedPlayer();
                    if (!player) {
                        return noGame();
                    }
                    const float value = params.getFloat("value");
                    if (value < 0.0f || value > MAX_DAMAGE_PERCENT) {
                        return outOfRange(id, 0.0f, MAX_DAMAGE_PERCENT);
                    }
                    scaleDamage(prefix, value);
                    const int difficulty = difficultyOf(*player);
                    const auto setting = std::string(prefix) + suffixOf(difficulty);
                    logger::info("World: {} set to {}%, {} now {}", id, value, setting, cheats_tools::game::floatSetting(setting.c_str()));
                    auto result = ActionResult::done(g_strings.format("world.damage.done", g_strings.get(std::string("action.") + id), value));
                    result.data = { { "value", value } };
                    return result;
                },
            .readValue = [=]() -> std::optional<ValueSpec> {
                const auto player = loadedPlayer();
                if (!player) {
                    return std::nullopt;
                }
                const int difficulty = difficultyOf(*player);
                const auto setting = std::string(prefix) + suffixOf(difficulty);
                return ValueSpec{ .value = percentOf(prefix, difficulty),
                    .min = 0.0f,
                    .max = MAX_DAMAGE_PERCENT,
                    .step = 5.0f,
                    .unit = "%",
                    .detail = g_strings.format("world.damage.detail", difficultyName(difficulty), cheats_tools::game::floatSetting(setting.c_str())) };
            } };
    }
}

namespace cheats_tools::areas::world
{
    /**
     * Registers the difficulty's actions: the difficulty, saved by the game, set as the pause menu does and refused in a
     * Survival save; and the damage the player takes and deals, each a percentage of every difficulty's game setting,
     * held in `settings`, the session tracker's, which puts them back at a load.
     */
    void registerDifficultyActions(ActionRegistry& registry, HeldSettings& settings)
    {
        g_settings = &settings;
        Action difficulty{ .id = DIFFICULTY, .actionClass = ActionClass::Persistent, .params = { { .name = "value", .type = ParamType::Int } }, .run = setDifficulty };
        difficulty.readValue = []() -> std::optional<ValueSpec> {
            const auto player = loadedPlayer();
            if (!player) {
                return std::nullopt;
            }
            const int now = difficultyOf(*player);
            return ValueSpec{ .value = static_cast<float>(now), .min = 0.0f, .max = static_cast<float>(MAX_DIFFICULTY), .detail = difficultyName(now) };
        };
        registry.add(std::move(difficulty));
        registry.add(damageAction(DAMAGE_TAKEN, TAKEN_SETTING));
        registry.add(damageAction(DAMAGE_DEALT, DEALT_SETTING));
    }

    /**
     * The difficulty and the damage multipliers at once, for devbench's `world`: each difficulty's settings as the
     * game has them now and the game's own.
     */
    json readDifficulty()
    {
        const auto player = loadedPlayer();
        if (!player) {
            return nullptr;
        }
        const int now = difficultyOf(*player);
        json settings = json::object();
        for (const auto prefix : { TAKEN_SETTING, DEALT_SETTING }) {
            for (const auto suffix : DIFFICULTY_SUFFIXES) {
                const auto name = std::string(prefix) + suffix;
                settings[name] = { { "now", cheats_tools::game::floatSetting(name.c_str()) }, { "game", gameValue(name) } };
            }
        }
        return { { "level", now },
            { "name", difficultyName(now) },
            { "survival", developer::isSurvival() },
            { "damageTaken", percentOf(TAKEN_SETTING, now) },
            { "damageDealt", percentOf(DEALT_SETTING, now) },
            { "settings", settings } };
    }
}
