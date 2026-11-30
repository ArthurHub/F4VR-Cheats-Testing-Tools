#include "PlayerActions.h"

#include <algorithm>
#include <array>
#include <map>
#include <string>
#include <variant>
#include <vector>

#include "areas/developer/SessionActions.h"
#include "areas/items/Inventory.h"
#include "f4vr/F4VRUtils.h"
#include "strings/Strings.h"

using cheats_tools::strings::g_strings;
using json = nlohmann::json;

namespace
{
    using namespace cheats_tools::actions;
    using namespace cheats_tools::areas::player;

    // the game settings the cheats hold, and the value each holds (the game's: fAVDCarryWeightBase 200,
    // fJumpFallHeightMin 600); the VR settings that make the engine keep god mode and immortality in Survival
    constexpr auto CARRY_WEIGHT_SETTING = "fAVDCarryWeightBase";
    constexpr float INFINITE_CARRY_WEIGHT_BASE = 999999.0f;
    constexpr auto FALL_HEIGHT_SETTING = "fJumpFallHeightMin";
    constexpr float NO_FALL_DAMAGE_HEIGHT = 1000000.0f;
    constexpr auto JUMP_HEIGHT_SETTING = "fJumpHeightMin";
    constexpr auto FORCE_GOD_MODE_SETTING = "bForceGodMode:VR";
    constexpr auto FORCE_IMMORTAL_SETTING = "bForceImmortal:VR";

    // the limits of the values' rows
    constexpr float MAX_RADIATION = 1000.0f;
    constexpr float MAX_CARRY_WEIGHT_BONUS = 100000.0f;
    constexpr float MIN_MULT = 0.1f;
    constexpr float MAX_MULT = 10.0f;
    constexpr float MIN_JUMP_HEIGHT = 10.0f;
    constexpr float MAX_JUMP_HEIGHT = 10000.0f;
    constexpr int MAX_SPECIAL = 99;
    constexpr int MAX_LEVEL = 999;
    constexpr int MAX_XP = 1000000;
    constexpr int MAX_PERK_POINTS = 255;

    // SpeedMult and AnimationMult are percentages: 100 is the game's 1×
    constexpr float PERCENT_SCALE = 100.0f;

    /**
     * A game setting or INI setting the mod changed, and its value before the mod's first change, put back when its
     * cheat turns off and when a save loads: the game does not save settings.
     */
    struct HeldSetting
    {
        RE::Setting* setting = nullptr;
        std::variant<float, bool> original;
    };

    /**
     * What the cheats the DLL refills each frame keep between frames.
     */
    struct Refills
    {
        bool infiniteAmmo = false;
        // each ammo, grenade or mine fired while infinite ammo is on, by its form, and the count it is held at
        std::map<RE::TESBoundObject*, std::uint32_t> ammoHeld;
        bool noReload = false;
        bool infiniteAP = false;
        bool noRadiation = false;
        float radsHeld = 0.0f;
    };

    std::map<std::string, HeldSetting, std::less<>> g_held;
    Refills g_refills;

    // the SPECIAL stats by the names a run gives
    constexpr std::array<const char*, 7> SPECIAL_STATS{ "strength", "perception", "endurance", "charisma", "intelligence", "agility", "luck" };

    RE::PlayerCharacter* loadedPlayer()
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        return player && player->loadedData ? player : nullptr;
    }

    RE::ActorValue& actorValues()
    {
        return *RE::ActorValue::GetSingleton();
    }

    /**
     * A SPECIAL stat's actor value by its name, null for another name.
     */
    RE::ActorValueInfo* specialStat(const std::string& name)
    {
        auto& values = actorValues();
        const std::array<RE::ActorValueInfo*, 7> stats{ values.strength, values.perception, values.endurance, values.charisma, values.intelligence, values.agility, values.luck };
        const auto found = std::ranges::find_if(SPECIAL_STATS, [&](const char* stat) {
            return name == stat;
        });
        return found == SPECIAL_STATS.end() ? nullptr : stats[static_cast<std::size_t>(found - SPECIAL_STATS.begin())];
    }

    /**
     * A game setting, else an INI setting, by its name; null where the game has neither.
     */
    RE::Setting* findSetting(const char* name)
    {
        if (const auto collection = RE::GameSettingCollection::GetSingleton()) {
            if (const auto setting = collection->GetSetting(name)) {
                return setting;
            }
        }
        return f4cf::f4vr::getIniSetting(name);
    }

    /**
     * Sets a float or binary setting and keeps its value from before the mod's first change. False where the game has
     * no such setting of that type.
     */
    bool holdSetting(const char* name, const std::variant<float, bool>& value)
    {
        const auto setting = findSetting(name);
        const bool isFloat = std::holds_alternative<float>(value);
        if (!setting || setting->GetType() != (isFloat ? RE::Setting::SETTING_TYPE::kFloat : RE::Setting::SETTING_TYPE::kBinary)) {
            logger::warn("Player: no {} setting {}", isFloat ? "float" : "binary", name);
            return false;
        }
        if (!g_held.contains(name)) {
            g_held.emplace(name, HeldSetting{ .setting = setting, .original = isFloat ? std::variant<float, bool>(setting->GetFloat()) : setting->GetBinary() });
        }
        if (isFloat) {
            setting->SetFloat(std::get<float>(value));
        } else {
            setting->SetBinary(std::get<bool>(value));
        }
        logger::info("Player: setting {} held", name);
        return true;
    }

    /**
     * Puts a held setting back to its value from before the mod changed it.
     */
    void releaseSetting(const std::string_view name)
    {
        const auto held = g_held.find(name);
        if (held == g_held.end()) {
            return;
        }
        if (const auto original = std::get_if<float>(&held->second.original)) {
            held->second.setting->SetFloat(*original);
        } else {
            held->second.setting->SetBinary(std::get<bool>(held->second.original));
        }
        logger::info("Player: setting {} put back", name);
        g_held.erase(held);
    }

    /**
     * A float setting's value now, 0 where the game has none.
     */
    float settingValue(const char* name)
    {
        const auto setting = findSetting(name);
        return setting && setting->GetType() == RE::Setting::SETTING_TYPE::kFloat ? setting->GetFloat() : 0.0f;
    }

    /**
     * Carry weight is derived from its game setting and Strength, and the engine keeps the result as the value's
     * stored base until Strength changes. Dropping that base and the cached values has it computed again, as
     * Actor::ResetDerivedActorValues does for every derived value.
     */
    void refreshCarryWeight(RE::PlayerCharacter& player)
    {
        player.avStorage.RemoveBaseActorValue(*actorValues().carryWeight);
        player.ClearCachedActorValues(false);
    }

    /**
     * Brings radiation to a target. The game keeps rads as damage that counts up from a maximum of 0, so both ways
     * go through the damage modifier: restoring would clamp it to 0.
     */
    void setRads(RE::PlayerCharacter& player, const float target)
    {
        const auto& rads = *actorValues().rads;
        player.ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, rads, target - player.GetActorValue(rads));
    }

    /**
     * Brings an actor value's current value to a target through its damage: restoring raises it toward its maximum,
     * damage lowers it.
     */
    void setCurrent(RE::PlayerCharacter& player, const RE::ActorValueInfo& info, const float target)
    {
        const float delta = target - player.GetActorValue(info);
        if (delta > 0.0f) {
            player.RestoreActorValue(info, delta);
        } else if (delta < 0.0f) {
            player.ModActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, info, delta);
        }
    }

    /**
     * Brings an actor value's current value to a target through its base value, so its modifiers (perks, chems) stay
     * on top of it.
     */
    void setThroughBase(RE::PlayerCharacter& player, const RE::ActorValueInfo& info, const float target)
    {
        const float delta = target - player.GetActorValue(info);
        player.SetBaseActorValue(info, player.GetBaseActorValue(info) + delta);
    }

    ActionResult noGame()
    {
        return ActionResult::refused(g_strings.get("player.noGame"));
    }

    std::string actionName(const std::string& id)
    {
        return g_strings.get("action." + id);
    }

    ActionResult switched(const std::string& id, const bool on)
    {
        auto result = ActionResult::done(g_strings.format(on ? "player.cheat.on" : "player.cheat.off", actionName(id)));
        result.data = { { "on", on } };
        return result;
    }

    ActionResult outOfRange(const std::string& id, const float min, const float max)
    {
        return ActionResult::refused(g_strings.format("player.value.range", actionName(id), min, max));
    }

    ActionResult valueSet(const std::string& id, const float value)
    {
        auto result = ActionResult::done(g_strings.format("player.value.set", actionName(id), value));
        result.data = { { "value", value } };
        return result;
    }

    /**
     * A flag cheat the console has too: god mode or immortality. The engine ignores the flag in a Survival save
     * (PlayerCharacter::IsGodMode and IsImmortal check the difficulty), so there the mod also holds the VR setting
     * that forces it. F4SEPlugins' survivalunlock patches that check out, and then the flag alone holds.
     */
    Action flagCheat(const char* id, void (*setFlag)(bool), bool (*isSet)(RE::PlayerCharacter&), const char* forceSetting)
    {
        auto turn = [=](const bool on) {
            setFlag(on);
            if (on && cheats_tools::areas::developer::isSurvival()) {
                holdSetting(forceSetting, true);
            } else if (!on) {
                releaseSetting(forceSetting);
            }
            logger::info("Player: {} {}", id, on ? "on" : "off");
            return switched(id, on);
        };
        return { .id = id,
            .actionClass = ActionClass::Temporary,
            .params = { { .name = "on", .type = ParamType::Bool } },
            .run =
                [=](const Params& params) {
                    return loadedPlayer() ? turn(params.getBool("on")) : noGame();
                },
            .isOn =
                [=] {
                    const auto p = loadedPlayer();
                    return p && isSet(*p);
                },
            .turnOff =
                [=] {
                    return turn(false);
                } };
    }

    /**
     * No clip: the player's collision, as the console's tcl toggles it, set to the state asked for.
     */
    ActionResult setNoClip(const bool on)
    {
        if (RE::TES::IsCollisionDisabled() != on) {
            RE::TES::GetSingleton()->ToggleCollision();
        }
        logger::info("Player: no clip {}", on ? "on" : "off");
        return switched(NO_CLIP, on);
    }

    /**
     * A cheat that holds a game setting while on, and puts it back off.
     */
    Action settingCheat(const char* id, const char* setting, const float heldValue, const bool carryWeight)
    {
        auto turn = [=](const bool on) {
            const auto p = loadedPlayer();
            if (!p) {
                return noGame();
            }
            if (on) {
                if (!holdSetting(setting, heldValue)) {
                    return ActionResult::failed(g_strings.format("player.noSetting", setting));
                }
            } else {
                releaseSetting(setting);
            }
            if (carryWeight) {
                refreshCarryWeight(*p);
            }
            return switched(id, on);
        };
        return { .id = id,
            .actionClass = ActionClass::Temporary,
            .params = { { .name = "on", .type = ParamType::Bool } },
            .run =
                [=](const Params& params) {
                    return turn(params.getBool("on"));
                },
            .isOn =
                [=] {
                    return g_held.contains(setting);
                },
            .turnOff =
                [=] {
                    return turn(false);
                } };
    }

    /**
     * A cheat the DLL refills each frame while on: its flag in the refills' state.
     */
    Action refillCheat(const char* id, bool Refills::* flag, std::function<void(RE::PlayerCharacter&, bool)> onChange = {})
    {
        auto turn = [=](const bool on) {
            const auto p = loadedPlayer();
            if (!p) {
                return noGame();
            }
            g_refills.*flag = on;
            if (onChange) {
                onChange(*p, on);
            }
            logger::info("Player: {} {}", id, on ? "on" : "off");
            return switched(id, on);
        };
        return { .id = id,
            .actionClass = ActionClass::Temporary,
            .params = { { .name = "on", .type = ParamType::Bool } },
            .run =
                [=](const Params& params) {
                    return turn(params.getBool("on"));
                },
            .isOn =
                [=] {
                    return g_refills.*flag;
                },
            .turnOff =
                [=] {
                    return turn(false);
                } };
    }

    /**
     * A persistent value action with a float `value` in a range, set by a handler.
     */
    Action valueAction(const char* id, const float min, const float max, std::function<void(RE::PlayerCharacter&, float)> set)
    {
        return { .id = id, .actionClass = ActionClass::Persistent, .params = { { .name = "value", .type = ParamType::Float } }, .run = [=](const Params& params) {
                    const auto p = loadedPlayer();
                    if (!p) {
                        return noGame();
                    }
                    const float value = params.getFloat("value");
                    if (value < min || value > max) {
                        return outOfRange(id, min, max);
                    }
                    set(*p, value);
                    logger::info("Player: {} set to {}", id, value);
                    return valueSet(id, value);
                } };
    }

    /**
     * The equipped weapons the refills look at: each one's form, its ammo (the weapon itself for a grenade or mine),
     * its magazine as built, and where it is equipped. Read under the equipped items' lock (AIProcess::middleHigh's
     * equippedItems, as Items » Bulk adds reads the held weapon).
     */
    struct EquippedWeapon
    {
        RE::BGSEquipIndex equipIndex;
        RE::TESBoundObject* ammo = nullptr;
        int magazine = 0;
        bool thrown = false;
    };

    std::vector<EquippedWeapon> equippedWeapons(RE::PlayerCharacter& player)
    {
        std::vector<EquippedWeapon> weapons;
        const auto middleHigh = player.currentProcess ? player.currentProcess->middleHigh : nullptr;
        if (!middleHigh) {
            return weapons;
        }
        const RE::BSAutoLock lock{ middleHigh->equippedItemsLock };
        for (const auto& equipped : middleHigh->equippedItems) {
            const auto weapon = equipped.item.object ? equipped.item.object->As<RE::TESObjectWEAP>() : nullptr;
            if (!weapon) {
                continue;
            }
            if (weapon->weaponData.type == RE::WEAPON_TYPE::kGrenade || weapon->weaponData.type == RE::WEAPON_TYPE::kMine) {
                weapons.push_back({ .equipIndex = equipped.equipIndex, .ammo = weapon, .magazine = 1, .thrown = true });
                continue;
            }
            const auto [ammo, magazine] = cheats_tools::areas::items::weaponAmmo(*weapon, equipped.item.instanceData.get());
            if (ammo) {
                weapons.push_back({ .equipIndex = equipped.equipIndex, .ammo = ammo, .magazine = std::max(magazine, 1), .thrown = false });
            }
        }
        return weapons;
    }

    /**
     * Infinite ammo: each ammo, grenade or mine equipped is held at the count it had when first seen while the cheat
     * is on, and at least one magazine.
     */
    void refillAmmo(RE::PlayerCharacter& player, const std::vector<EquippedWeapon>& weapons)
    {
        for (const auto& weapon : weapons) {
            const auto have = player.GetInventoryObjectCount(weapon.ammo);
            const auto held = g_refills.ammoHeld.try_emplace(weapon.ammo, std::max(have, static_cast<std::uint32_t>(weapon.magazine))).first->second;
            if (have < held) {
                const auto after = cheats_tools::areas::items::addToPlayer(player, *weapon.ammo, held - have);
                logger::debug("Player: infinite ammo added {} of {:08X}: {} -> {}", held - have, weapon.ammo->GetFormID(), have, after);
            }
        }
    }

    /**
     * No reload: the rounds loaded in each weapon equipped set back to its magazine, as many as the player has.
     */
    void refillMagazine(RE::PlayerCharacter& player, const std::vector<EquippedWeapon>& weapons)
    {
        for (const auto& weapon : weapons) {
            if (weapon.thrown) {
                continue;
            }
            const auto have = player.GetInventoryObjectCount(weapon.ammo);
            const auto full = std::min(static_cast<std::uint32_t>(weapon.magazine), have);
            if (player.GetCurrentAmmoCount(weapon.equipIndex) < full) {
                player.SetCurrentAmmoCount(weapon.equipIndex, full);
            }
        }
    }

    json currentAndMax(RE::PlayerCharacter& player, const RE::ActorValueInfo* info)
    {
        return info ? json{ { "current", player.GetActorValue(*info) }, { "max", player.GetPermanentActorValue(*info) }, { "base", player.GetBaseActorValue(*info) } } : json();
    }
}

namespace cheats_tools::areas::player
{
    /**
     * Registers the Player area's actions. The cheats are temporary: god mode, immortality and no clip set the flags
     * the console's tgm, tim and tcl set (PlayerCharacter::SetGodMode and SetImmortal, TES::ToggleCollision); infinite
     * carry weight and no fall damage hold a game setting; infinite ammo, no reload, infinite AP and no radiation are
     * refilled each frame (`onFrameUpdate`). The values are persistent: the game saves them, but for jump height, a
     * game setting a load puts back.
     */
    void registerPlayerActions(ActionRegistry& registry)
    {
        registry.add(flagCheat(
            GOD_MODE,
            &RE::PlayerCharacter::SetGodMode,
            [](RE::PlayerCharacter& p) {
                return p.IsGodMode();
            },
            FORCE_GOD_MODE_SETTING));
        registry.add(flagCheat(
            IMMORTAL,
            &RE::PlayerCharacter::SetImmortal,
            [](RE::PlayerCharacter& p) {
                return p.IsImmortal();
            },
            FORCE_IMMORTAL_SETTING));
        registry.add({ .id = NO_CLIP,
            .actionClass = ActionClass::Temporary,
            .params = { { .name = "on", .type = ParamType::Bool } },
            .run =
                [](const Params& params) {
                    return loadedPlayer() ? setNoClip(params.getBool("on")) : noGame();
                },
            .isOn =
                [] {
                    return loadedPlayer() && RE::TES::IsCollisionDisabled();
                },
            .turnOff =
                [] {
                    return setNoClip(false);
                } });
        registry.add(refillCheat(NO_RADIATION, &Refills::noRadiation, [](RE::PlayerCharacter& p, const bool on) {
            g_refills.radsHeld = on ? p.GetActorValue(*actorValues().rads) : 0.0f;
        }));
        registry.add(refillCheat(INFINITE_AMMO, &Refills::infiniteAmmo, [](RE::PlayerCharacter&, bool) {
            g_refills.ammoHeld.clear();
        }));
        registry.add(refillCheat(NO_RELOAD, &Refills::noReload));
        registry.add(refillCheat(INFINITE_AP, &Refills::infiniteAP));
        registry.add(settingCheat(INFINITE_CARRY_WEIGHT, CARRY_WEIGHT_SETTING, INFINITE_CARRY_WEIGHT_BASE, true));
        registry.add(settingCheat(NO_FALL_DAMAGE, FALL_HEIGHT_SETTING, NO_FALL_DAMAGE_HEIGHT, false));

        registry.add(valueAction(HEALTH, 1.0f, 1000000.0f, [](RE::PlayerCharacter& p, const float value) {
            const auto& health = *actorValues().health;
            setCurrent(p, health, std::min(value, p.GetPermanentActorValue(health)));
        }));
        registry.add(valueAction(AP, 0.0f, 1000000.0f, [](RE::PlayerCharacter& p, const float value) {
            const auto& ap = *actorValues().actionPoints;
            setCurrent(p, ap, std::min(value, p.GetPermanentActorValue(ap)));
        }));
        registry.add(valueAction(RADIATION, 0.0f, MAX_RADIATION, [](RE::PlayerCharacter& p, const float value) {
            setRads(p, value);
            g_refills.radsHeld = std::min(g_refills.radsHeld, value);
        }));
        registry.add({ .id = RESTORE, .actionClass = ActionClass::Persistent, .run = [](const Params&) {
                          const auto p = loadedPlayer();
                          if (!p) {
                              return noGame();
                          }
                          // radiation first: rads lower the health a restore reaches
                          setRads(*p, 0.0f);
                          p->RestoreFullHealthAndConditions();
                          const auto& ap = *actorValues().actionPoints;
                          setCurrent(*p, ap, p->GetPermanentActorValue(ap));
                          logger::info("Player: restored");
                          return ActionResult::done(g_strings.get("player.restore.done"));
                      } });
        registry.add(valueAction(CARRY_WEIGHT_BONUS, -MAX_CARRY_WEIGHT_BONUS, MAX_CARRY_WEIGHT_BONUS, [](RE::PlayerCharacter& p, const float value) {
            const auto& carryWeight = *actorValues().carryWeight;
            p.ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, carryWeight, value - p.GetModifier(RE::ACTOR_VALUE_MODIFIER::kPermanent, carryWeight));
        }));
        registry.add(valueAction(SPEED, MIN_MULT, MAX_MULT, [](RE::PlayerCharacter& p, const float value) {
            setThroughBase(p, *actorValues().speedMult, value * PERCENT_SCALE);
        }));
        registry.add(valueAction(ANIMATION_SPEED, MIN_MULT, MAX_MULT, [](RE::PlayerCharacter& p, const float value) {
            setThroughBase(p, *actorValues().animationMult, value * PERCENT_SCALE);
        }));
        registry.add(valueAction(JUMP_HEIGHT, MIN_JUMP_HEIGHT, MAX_JUMP_HEIGHT, [](RE::PlayerCharacter&, const float value) {
            holdSetting(JUMP_HEIGHT_SETTING, value);
        }));

        registry.add({ .id = SPECIAL,
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "stat", .type = ParamType::String }, { .name = "value", .type = ParamType::Int } },
            .run = [](const Params& params) {
                const auto p = loadedPlayer();
                if (!p) {
                    return noGame();
                }
                const auto& name = params.getString("stat");
                const auto stat = specialStat(name);
                if (!stat) {
                    return ActionResult::refused(g_strings.format("player.special.badStat", name));
                }
                const int value = params.getInt("value");
                if (value < 1 || value > MAX_SPECIAL) {
                    return outOfRange(SPECIAL, 1.0f, static_cast<float>(MAX_SPECIAL));
                }
                p->SetBaseActorValue(*stat, static_cast<float>(value));
                logger::info("Player: {} set to {}", name, value);
                auto result = ActionResult::done(g_strings.format("player.special.done", name, value));
                result.data = { { "stat", name }, { "value", value } };
                return result;
            } });
        registry.add({ .id = LEVEL, .actionClass = ActionClass::Persistent, .params = { { .name = "value", .type = ParamType::Int } }, .run = [](const Params& params) {
                          const auto p = loadedPlayer();
                          if (!p) {
                              return noGame();
                          }
                          const int value = params.getInt("value");
                          if (value < 1 || value > MAX_LEVEL) {
                              return outOfRange(LEVEL, 1.0f, static_cast<float>(MAX_LEVEL));
                          }
                          // the game's own level-up, as the console's setlevel: it only raises the level, with the perk points,
                          // health and experience of each level it passes
                          if (value < p->GetLevel()) {
                              return ActionResult::refused(g_strings.format("player.level.lower", p->GetLevel()));
                          }
                          p->RaiseLevelTo(static_cast<std::uint32_t>(value));
                          logger::info("Player: level set to {}, now {}", value, p->GetLevel());
                          auto result = ActionResult::done(g_strings.format("player.level.done", p->GetLevel()));
                          result.data = { { "level", static_cast<int>(p->GetLevel()) } };
                          return result;
                      } });
        registry.add({ .id = ADD_XP, .actionClass = ActionClass::Persistent, .params = { { .name = "count", .type = ParamType::Int } }, .run = [](const Params& params) {
                          const auto p = loadedPlayer();
                          if (!p) {
                              return noGame();
                          }
                          const int count = params.getInt("count");
                          if (count < 1 || count > MAX_XP) {
                              return outOfRange(ADD_XP, 1.0f, static_cast<float>(MAX_XP));
                          }
                          // direct: the amount as given, with no bonus from Intelligence or perks, as Game.RewardPlayerXP's abDirect
                          p->RewardExperience(static_cast<float>(count), true, nullptr, nullptr);
                          logger::info("Player: {} XP given", count);
                          auto result = ActionResult::done(g_strings.format("player.addXP.done", count));
                          result.data = { { "count", count } };
                          return result;
                      } });
        registry.add({ .id = ADD_PERK_POINTS, .actionClass = ActionClass::Persistent, .params = { { .name = "count", .type = ParamType::Int } }, .run = [](const Params& params) {
                          const auto p = loadedPlayer();
                          if (!p) {
                              return noGame();
                          }
                          const int count = params.getInt("count");
                          if (count < 1 || count > MAX_PERK_POINTS) {
                              return outOfRange(ADD_PERK_POINTS, 1.0f, static_cast<float>(MAX_PERK_POINTS));
                          }
                          const int points = std::min(static_cast<int>(static_cast<std::uint8_t>(p->perkCount)) + count, MAX_PERK_POINTS);
                          p->SetPerkCount(static_cast<std::uint8_t>(points));
                          logger::info("Player: {} perk points added, {} to spend", count, points);
                          auto result = ActionResult::done(g_strings.format("player.addPerkPoints.done", count, points));
                          result.data = { { "perkPoints", points } };
                          return result;
                      } });
    }

    /**
     * Each frame while the player is loaded: the cheats the DLL refills. Infinite AP leaves AP to god mode, which has
     * its own.
     */
    void onFrameUpdate()
    {
        const auto p = loadedPlayer();
        if (!p || !(g_refills.infiniteAmmo || g_refills.noReload || g_refills.infiniteAP || g_refills.noRadiation)) {
            return;
        }
        if (g_refills.infiniteAmmo || g_refills.noReload) {
            const auto weapons = equippedWeapons(*p);
            if (g_refills.infiniteAmmo) {
                refillAmmo(*p, weapons);
            }
            if (g_refills.noReload) {
                refillMagazine(*p, weapons);
            }
        }
        if (g_refills.infiniteAP && !p->IsGodMode()) {
            const auto& ap = *actorValues().actionPoints;
            if (const float max = p->GetPermanentActorValue(ap); p->GetActorValue(ap) < max) {
                setCurrent(*p, ap, max);
            }
        }
        if (g_refills.noRadiation) {
            if (p->GetActorValue(*actorValues().rads) > g_refills.radsHeld) {
                setRads(*p, g_refills.radsHeld);
            }
        }
    }

    /**
     * On a new game and each save load: every cheat off and every setting put back, as a load starts without them.
     * God mode, immortality and no clip are cleared whoever set them, as the game keeps them across a load.
     */
    void onSessionLoaded()
    {
        RE::PlayerCharacter::SetGodMode(false);
        RE::PlayerCharacter::SetImmortal(false);
        if (RE::TES::IsCollisionDisabled()) {
            RE::TES::GetSingleton()->ToggleCollision();
        }
        const bool carryWeightHeld = g_held.contains(CARRY_WEIGHT_SETTING);
        while (!g_held.empty()) {
            releaseSetting(g_held.begin()->first);
        }
        g_refills = {};
        if (const auto p = loadedPlayer(); p && carryWeightHeld) {
            refreshCarryWeight(*p);
        }
    }

    /**
     * Every cheat and value at once, for devbench's `player`: a script checks a change against it.
     */
    json readPlayer()
    {
        const auto p = loadedPlayer();
        if (!p) {
            return { { "loaded", false } };
        }
        auto& values = actorValues();
        json special = json::object();
        for (const auto stat : SPECIAL_STATS) {
            special[stat] = currentAndMax(*p, specialStat(stat));
        }
        json held = json::object();
        for (const auto& [name, setting] : g_held) {
            held[name] = std::visit(
                [](auto original) {
                    return json(original);
                },
                setting.original);
        }
        return { { "loaded", true },
            { "survival", developer::isSurvival() },
            { "cheats",
                { { "godMode", p->IsGodMode() },
                    { "immortal", p->IsImmortal() },
                    { "noClip", RE::TES::IsCollisionDisabled() },
                    { "infiniteAmmo", g_refills.infiniteAmmo },
                    { "noReload", g_refills.noReload },
                    { "infiniteAP", g_refills.infiniteAP },
                    { "noRadiation", g_refills.noRadiation },
                    { "infiniteCarryWeight", g_held.contains(CARRY_WEIGHT_SETTING) },
                    { "noFallDamage", g_held.contains(FALL_HEIGHT_SETTING) } } },
            { "health", currentAndMax(*p, values.health) },
            { "ap", currentAndMax(*p, values.actionPoints) },
            { "rads", currentAndMax(*p, values.rads) },
            { "carryWeight",
                { { "total", p->GetActorValue(*values.carryWeight) },
                    { "bonus", p->GetModifier(RE::ACTOR_VALUE_MODIFIER::kPermanent, *values.carryWeight) },
                    { "baseSetting", settingValue(CARRY_WEIGHT_SETTING) } } },
            { "speedMult", currentAndMax(*p, values.speedMult) },
            { "animationMult", currentAndMax(*p, values.animationMult) },
            { "jumpHeight", settingValue(JUMP_HEIGHT_SETTING) },
            { "fallHeight", settingValue(FALL_HEIGHT_SETTING) },
            { "special", special },
            { "level", p->GetLevel() },
            { "xp", p->GetActorValue(*values.experience) },
            { "perkPoints", static_cast<int>(static_cast<std::uint8_t>(p->perkCount)) },
            { "heldSettings", held } };
    }
}
