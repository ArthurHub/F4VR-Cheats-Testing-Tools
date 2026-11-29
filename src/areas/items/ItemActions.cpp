#include "ItemActions.h"

#include <format>
#include <optional>
#include <utility>
#include <vector>

#include "Config.h"
#include "ItemScan.h"
#include "items/GameText.h"
#include "search/Search.h"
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
     * What an add gave: how many of the item the player has then, and the ammo that came with a weapon.
     */
    struct Added
    {
        std::uint32_t have = 0;
        std::string ammoName;
        int ammoCount = 0;
        int magazine = 0;
    };

    /**
     * Adds an amount of an item to the player. A weapon brings iMagazinesWithWeapon magazines of its ammo, once whatever
     * the amount, at most MAX_AMMO_WITH_WEAPON rounds: the caliber and magazine of the weapon as the game built it
     * (addedWeaponAmmo). Ammo that holds charges (its health, as a fusion core's) is a magazine each: a gatling laser's
     * capacity counts its shots.
     */
    Added addItem(RE::PlayerCharacter& player, RE::TESBoundObject& object, const std::uint32_t count)
    {
        const auto weapon = object.As<RE::TESObjectWEAP>();
        const auto before = weapon ? stackCounts(player, object) : StackCounts();
        Added added{ .have = addToPlayer(player, object, count) };
        const int magazines = cheat_tools_vr::g_config.magazinesWithWeapon;
        if (weapon && magazines > 0) {
            if (const auto [ammo, magazine] = addedWeaponAmmo(player, *weapon, before); ammo) {
                const int capacity = ammo->data.health > 0 ? 1 : (std::max)(magazine, 1);
                added.ammoCount = (std::min)(capacity * magazines, MAX_AMMO_WITH_WEAPON);
                added.ammoName = cheat_tools_vr::items::gameTextToUtf8(RE::TESFullName::GetFullName(*ammo, false));
                added.magazine = magazine;
                addToPlayer(player, *ammo, static_cast<std::uint32_t>(added.ammoCount));
                logger::info("Items: with {} x {} ({:08X})", added.ammoCount, added.ammoName, ammo->GetFormID());
            }
        }
        return added;
    }

    /**
     * Adds an item of the index, by its plugin and local form ID, in an amount, a weapon with its ammo (addItem).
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

        const auto added = addItem(*player, *object, static_cast<std::uint32_t>(count));
        const std::string name(index->name(*place));
        logger::info("Items: added {} x {} ({:08X}), the player has {}", count, entry.name, entry.formId, added.have);
        auto result = ActionResult::done(added.ammoCount > 0 ? g_strings.format("items.add.doneWithAmmo", count, name, added.ammoCount, added.ammoName, added.have)
                                                             : g_strings.format("items.add.done", count, name, added.have));
        result.data = { { "name", name }, { "count", count }, { "have", static_cast<int>(added.have) } };
        if (added.ammoCount > 0) {
            result.data.emplace_back("ammo", added.ammoName);
            result.data.emplace_back("ammoCount", added.ammoCount);
            result.data.emplace_back("magazine", added.magazine);
        }
        return result;
    }

    /**
     * Adds an amount of every item the item browser lists for a source, a type and a query, as its Each of the n listed
     * row does, a weapon with its ammo as Add gives it. Refused for nothing listed and for more than MAX_ADD_EACH.
     */
    ActionResult addEach(const Params& params)
    {
        using cheat_tools_vr::areas::items::MAX_ADD_EACH;
        const int count = params.getInt("count");
        if (count < 1 || count > MAX_COUNT) {
            return ActionResult::refused(g_strings.format("items.add.badCount", MAX_COUNT));
        }
        const auto player = RE::PlayerCharacter::GetSingleton();
        const auto index = cheat_tools_vr::areas::items::itemIndex();
        if (!player || !player->loadedData || !index) {
            return ActionResult::refused(g_strings.get("items.notRead"));
        }
        const auto source = index->sourceById(params.getString("source"));
        const auto filter = index->filterById(params.getString("type"));
        if (!source || !filter) {
            return ActionResult::refused(g_strings.format("items.each.unknown", params.getString("source"), params.getString("type")));
        }
        const auto listed = index->find(*source, *filter, cheat_tools_vr::search::SearchQuery(params.getString("query")));
        if (listed.empty()) {
            return ActionResult::refused(g_strings.get("items.each.none"));
        }
        if (listed.size() > MAX_ADD_EACH) {
            return ActionResult::refused(g_strings.format("items.each.tooMany", listed.size(), MAX_ADD_EACH));
        }
        int added = 0;
        for (const auto place : listed) {
            if (const auto object = RE::TESForm::GetFormByID<RE::TESBoundObject>(index->entries()[place].formId)) {
                addItem(*player, *object, static_cast<std::uint32_t>(count));
                ++added;
            }
        }
        logger::info("Items: added {} each of {} items", count, added);
        auto result = ActionResult::done(g_strings.format("items.each.done", count, added));
        result.data = { { "count", count }, { "items", added } };
        return result;
    }
}

namespace cheat_tools_vr::areas::items
{
    /**
     * Registers the Items area's actions: Add and Add each, persistent, as what they add is the save's.
     */
    void registerItemActions(ActionRegistry& registry)
    {
        registry.add({ .id = ADD,
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "item", .type = ParamType::Form }, { .name = "count", .type = ParamType::Int, .defaultValue = 1 } },
            .run = add });
        registry.add({ .id = ADD_EACH,
            .actionClass = ActionClass::Persistent,
            .params = { { .name = "source", .type = ParamType::String, .defaultValue = std::string("all") },
                { .name = "type", .type = ParamType::String, .defaultValue = std::string("all") },
                { .name = "query", .type = ParamType::String, .defaultValue = std::string() },
                { .name = "count", .type = ParamType::Int, .defaultValue = 1 } },
            .run = addEach });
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
     * the run, as the load order does not change; listed as the config's [Items] says at each ask, so a change of it
     * shows at once. Null before the data is loaded. Game thread only.
     */
    const ItemIndex* itemIndex()
    {
        if (!g_itemIndex && g_gameDataLoaded) {
            g_itemIndex = scanItems();
        }
        if (!g_itemIndex) {
            return nullptr;
        }
        g_itemIndex->setOptions({ .collapseSameNames = g_config.collapseSameNames, .hideData = g_config.hideDataItems, .hideTags = g_config.hideSortingTags });
        return &*g_itemIndex;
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
