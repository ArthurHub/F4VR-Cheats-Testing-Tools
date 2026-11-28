#include "ItemActions.h"

#include <format>
#include <optional>
#include <utility>
#include <vector>

#include "Config.h"
#include "ItemScan.h"
#include "items/GameText.h"
#include "strings/Strings.h"

using cheat_tools_vr::strings::g_strings;
using namespace cheat_tools_vr::actions;
using cheat_tools_vr::items::ItemIndex;

namespace
{
    // the most of an item one Add gives
    constexpr int MAX_COUNT = 1'000'000;

    // the most rounds a weapon comes with, whatever its magazine
    constexpr int MAX_AMMO_WITH_WEAPON = 500;

    bool g_gameDataLoaded = false;
    std::optional<ItemIndex> g_itemIndex;

    /**
     * Adds an item to the player's inventory, silently, as RobCo PALM's Spawner does on VR
     * (TESObjectREFR::AddInventoryItem, address library 78185), and gives back how many the player has then
     * (GetInventoryObjectCount, 333415).
     */
    std::uint32_t addToPlayer(RE::PlayerCharacter& player, RE::TESBoundObject& object, const std::uint32_t count)
    {
        player.AddInventoryItem(&object, nullptr, count, nullptr, nullptr, nullptr);
        return player.GetInventoryObjectCount(&object);
    }

    using StackCounts = std::vector<std::pair<const RE::BGSInventoryItem::Stack*, std::uint32_t>>;

    /**
     * Each stack of an item in the player's inventory with its count, read under the inventory's lock, as RobCo PALM
     * reads it on VR (TESObjectREFR::inventoryList at 0xF8).
     */
    StackCounts stackCounts(const RE::PlayerCharacter& player, const RE::TESBoundObject& object)
    {
        StackCounts counts;
        if (!player.inventoryList) {
            return counts;
        }
        const RE::BSAutoReadLock lock{ player.inventoryList->rwLock };
        for (const auto& item : player.inventoryList->data) {
            if (item.object != &object) {
                continue;
            }
            for (auto stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
                counts.emplace_back(stack, stack->GetCount());
            }
        }
        return counts;
    }

    /**
     * The ammo and magazine of a weapon as the game built it, with the mods of its default template that may change
     * either (Combined Arms' rifles get their caliber from a receiver): the instance data of the stack an add made or
     * grew, by the counts from before it. The base weapon's where no stack has instance data.
     */
    std::pair<RE::TESAmmo*, int> addedWeaponAmmo(const RE::PlayerCharacter& player, const RE::TESObjectWEAP& weapon, const StackCounts& before)
    {
        std::pair<RE::TESAmmo*, int> ammo{ weapon.weaponData.ammo, weapon.weaponData.ammoCapacity };
        if (!player.inventoryList) {
            return ammo;
        }
        const RE::BSAutoReadLock lock{ player.inventoryList->rwLock };
        for (const auto& item : player.inventoryList->data) {
            if (item.object != &weapon) {
                continue;
            }
            for (auto stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
                const auto old = std::ranges::find(before, stack, &StackCounts::value_type::first);
                if (old != before.end() && old->second >= stack->GetCount()) {
                    continue;
                }
                const auto extra = stack->extra ? stack->extra->GetByType<RE::ExtraInstanceData>() : nullptr;
                if (extra && extra->data) {
                    const auto data = static_cast<const RE::TESObjectWEAP::InstanceData*>(extra->data.get());
                    return { data->ammo, data->ammoCapacity };
                }
            }
        }
        return ammo;
    }

    /**
     * Adds an item of the index, by its plugin and local form ID, in an amount. A weapon brings iMagazinesWithWeapon
     * magazines of its ammo, once whatever the amount, at most MAX_AMMO_WITH_WEAPON rounds: the caliber and magazine
     * of the weapon as the game built it (addedWeaponAmmo). Ammo that holds charges (its health, as a fusion core's) is
     * a magazine each: a gatling laser's capacity counts its shots.
     */
    ActionResult add(const Params& params)
    {
        const auto& ref = params.getForm("item");
        const int count = params.getInt("count");
        if (count < 1 || count > MAX_COUNT) {
            return ActionResult::refused(g_strings.format("items.add.badCount", MAX_COUNT));
        }
        const auto player = RE::PlayerCharacter::GetSingleton();
        const auto index = cheat_tools_vr::areas::items::itemIndex();
        if (!player || !player->loadedData || !index) {
            return ActionResult::refused(g_strings.get("items.notRead"));
        }
        const auto place = index->findForm(ref.plugin, ref.localId);
        if (!place) {
            return ActionResult::refused(g_strings.format("items.add.notFound", std::format("0x{:X}", ref.localId), ref.plugin));
        }
        const auto& entry = index->entries()[*place];
        const auto object = RE::TESForm::GetFormByID<RE::TESBoundObject>(entry.formId);
        if (!object) {
            return ActionResult::failed(g_strings.format("items.add.noForm", std::format("{:08X}", entry.formId)));
        }

        const auto weapon = object->As<RE::TESObjectWEAP>();
        const auto before = weapon ? stackCounts(*player, *object) : StackCounts();
        const auto have = addToPlayer(*player, *object, static_cast<std::uint32_t>(count));
        logger::info("Items: added {} x {} ({:08X}), the player has {}", count, entry.name, entry.formId, have);
        auto result = ActionResult::done(g_strings.format("items.add.done", count, entry.name, have));
        result.data = { { "name", entry.name }, { "count", count }, { "have", static_cast<int>(have) } };

        const int magazines = cheat_tools_vr::g_config.magazinesWithWeapon;
        if (weapon && magazines > 0) {
            if (const auto [ammo, magazine] = addedWeaponAmmo(*player, *weapon, before); ammo) {
                const int capacity = ammo->data.health > 0 ? 1 : (std::max)(magazine, 1);
                const int ammoCount = (std::min)(capacity * magazines, MAX_AMMO_WITH_WEAPON);
                const auto ammoName = cheat_tools_vr::items::gameTextToUtf8(RE::TESFullName::GetFullName(*ammo, false));
                addToPlayer(*player, *ammo, static_cast<std::uint32_t>(ammoCount));
                logger::info("Items: with {} x {} ({:08X})", ammoCount, ammoName, ammo->GetFormID());
                result.message = g_strings.format("items.add.doneWithAmmo", count, entry.name, ammoCount, ammoName, have);
                result.data.emplace_back("ammo", ammoName);
                result.data.emplace_back("ammoCount", ammoCount);
                result.data.emplace_back("magazine", magazine);
            }
        }
        return result;
    }
}

namespace cheat_tools_vr::areas::items
{
    /**
     * Registers the Items area's actions: Add, persistent, as what it adds is the save's.
     */
    void registerItemActions(ActionRegistry& registry)
    {
        registry.add({ .id = ADD,
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "item", .type = ParamType::Form }, { .name = "count", .type = ParamType::Int, .defaultValue = 1 } },
            .run = add });
    }

    /**
     * Told once the game's data is loaded, from which the items can be read.
     */
    void setGameDataLoaded()
    {
        g_gameDataLoaded = true;
    }

    /**
     * The items of the load order, read the first time they are asked for once the game's data is loaded, and kept for
     * the run, as the load order does not change. Null before the data is loaded. Game thread only.
     */
    const ItemIndex* itemIndex()
    {
        if (!g_itemIndex && g_gameDataLoaded) {
            g_itemIndex = scanItems();
        }
        return g_itemIndex ? &*g_itemIndex : nullptr;
    }

    /**
     * How many of an item the player has, 0 with no player loaded. Game thread only.
     */
    int inventoryCount(const std::uint32_t formId)
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        const auto object = RE::TESForm::GetFormByID<RE::TESBoundObject>(formId);
        return player && player->loadedData && object ? static_cast<int>(player->GetInventoryObjectCount(object)) : 0;
    }
}
