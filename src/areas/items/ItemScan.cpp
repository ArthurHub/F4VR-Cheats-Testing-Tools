#include "ItemScan.h"

#include <chrono>
#include <unordered_map>
#include <unordered_set>

#include "items/GameText.h"

using namespace cheat_tools_vr::items;

namespace
{
    // a light plugin's forms start with FE, then its 12-bit index; runtime forms start with FF and have no plugin
    constexpr std::uint32_t LIGHT_PREFIX = 0xFE000000;
    constexpr std::uint32_t RUNTIME_PREFIX = 0xFF000000;

    // the non-playable flags (xEdit's record definitions): an armor's record flag, a weapon's data flag (CommonLibF4's
    // WEAPON_FLAGS::kNotPlayable) and an ammo's data flag, which RPS UI Framework's Spawner reads on VR too
    constexpr std::uint32_t ARMOR_NON_PLAYABLE = 0x4;
    constexpr std::int8_t AMMO_NON_PLAYABLE = 0x2;

    // a book's data flag that it gives a perk as it is read (xEdit: BOOK DNAM "Add Perk"): a magazine
    constexpr std::int8_t BOOK_ADDS_PERK = 0x10;

    // an aid item's data flag that it is a medicine (xEdit: ALCH ENIT "Medicine"), as RadAway, which has no chem keyword
    constexpr std::uint32_t AID_MEDICINE = 0x10000;

    // the keyword of armor only creatures wear, as a super mutant's harness
    constexpr std::string_view PLAYER_CANNOT_EQUIP = "playerCannotEquip";

    // the attach point of a legendary effect's mod
    constexpr std::string_view LEGENDARY_ATTACH_POINT = "ap_Legendary";

    // no typed keyword's index
    constexpr std::uint16_t NO_KEYWORD_INDEX = 0xFFFF;

    /**
     * The groups under each type, in the order the Type list shows them. A group is found by its keywords' editor IDs
     * (any of `keywords`, or one that starts with one of `prefixes`), so a mod's items that carry the vanilla keywords
     * join it; a group with neither is found by its own rule in groupsByRule. Checked against the game's items with
     * devbench's items and its keywords.
     */
    struct GroupRule
    {
        const char* id;
        ItemType type;
        std::vector<std::string_view> keywords;
        std::vector<std::string_view> prefixes;
    };

    const std::vector<GroupRule>& groupRules()
    {
        static const std::vector<GroupRule> rules{
            { .id = "weapons.ballistic", .type = ItemType::Weapon, .keywords = { "WeaponTypeBallistic" } },
            { .id = "weapons.energy",
                .type = ItemType::Weapon,
                .keywords = { "WeaponTypeLaser",
                    "WeaponTypePlasma",
                    "WeaponTypeGatlingLaser",
                    "WeaponTypeAlienBlaster",
                    "WeaponTypeCryolater",
                    "WeaponTypeGammaGun",
                    "dn_weap_EnergyGun" } },
            { .id = "weapons.explosives", .type = ItemType::Weapon },
            { .id = "weapons.heavy", .type = ItemType::Weapon, .keywords = { "WeaponTypeHeavyGun" } },
            { .id = "weapons.melee", .type = ItemType::Weapon },
            { .id = "weapons.unarmed", .type = ItemType::Weapon, .keywords = { "WeaponTypeUnarmed" } },
            { .id = "weapons.legendary", .type = ItemType::Weapon },
            { .id = "armor.apparel", .type = ItemType::Armor },
            { .id = "armor.combat", .type = ItemType::Armor, .prefixes = { "ma_armor_Combat" } },
            { .id = "armor.leather", .type = ItemType::Armor, .prefixes = { "ma_armor_Leather" } },
            { .id = "armor.metal", .type = ItemType::Armor, .prefixes = { "ma_armor_Metal" } },
            { .id = "armor.raider", .type = ItemType::Armor, .prefixes = { "ma_armor_Raider" } },
            { .id = "armor.synth", .type = ItemType::Armor, .prefixes = { "ma_armor_Synth" } },
            { .id = "armor.marine", .type = ItemType::Armor, .prefixes = { "DLC03_ma_armor_Marine" } },
            { .id = "armor.trapper", .type = ItemType::Armor, .prefixes = { "DLC03_ma_armor_Trapper" } },
            { .id = "armor.disciples", .type = ItemType::Armor, .prefixes = { "DLC04_ma_armor_Disciples" } },
            { .id = "armor.operators", .type = ItemType::Armor, .prefixes = { "DLC04_ma_armor_Operators" } },
            { .id = "armor.pack", .type = ItemType::Armor, .prefixes = { "DLC04_ma_armor_Pack" } },
            { .id = "armor.power", .type = ItemType::Armor, .keywords = { "ArmorTypePower" } },
            { .id = "armor.legendary", .type = ItemType::Armor },
            { .id = "aid.chems", .type = ItemType::Aid, .keywords = { "ObjectTypeChem", "ObjectTypeStimpak" } },
            { .id = "aid.food", .type = ItemType::Aid, .keywords = { "ObjectTypeFood" } },
            { .id = "aid.drinks", .type = ItemType::Aid, .keywords = { "ObjectTypeDrink", "ObjectTypeWater", "ObjectTypeAlcohol", "ObjectTypeNukaCola", "ObjectTypeCaffeinated" } },
            { .id = "books.magazines", .type = ItemType::Book },
            { .id = "misc.components", .type = ItemType::Misc },
            { .id = "misc.bobbleheads", .type = ItemType::Misc, .keywords = { "BobbleheadKeyword" } },
        };
        return rules;
    }

    std::uint64_t groupBit(const std::string_view id)
    {
        const auto& rules = groupRules();
        for (std::size_t i = 0; i < rules.size(); ++i) {
            if (rules[i].id == id) {
                return 1ull << i;
            }
        }
        return 0;
    }

    /**
     * The groups of a type, as bits, so an item keeps only the groups of its own type: a misc item with a food keyword
     * is in no aid group.
     */
    std::uint64_t groupsOfType(const ItemType type)
    {
        const auto& rules = groupRules();
        std::uint64_t bits = 0;
        for (std::size_t i = 0; i < rules.size(); ++i) {
            if (rules[i].type == type) {
                bits |= 1ull << i;
            }
        }
        return bits;
    }

    bool sameText(const std::string_view a, const std::string_view b)
    {
        return a.size() == b.size() && _strnicmp(a.data(), b.data(), a.size()) == 0;
    }

    bool startsWith(const std::string_view text, const std::string_view prefix)
    {
        return !prefix.empty() && text.size() >= prefix.size() && sameText(text.substr(0, prefix.size()), prefix);
    }

    /**
     * The groups each keyword of the load order puts an item in, by the rules' editor IDs. Keywords keep their editor IDs
     * in the game (BGSKeyword::formEditorID).
     */
    std::unordered_map<const RE::BGSKeyword*, std::uint64_t> keywordGroups(RE::TESDataHandler& dataHandler)
    {
        std::unordered_map<const RE::BGSKeyword*, std::uint64_t> groups;
        const auto& rules = groupRules();
        for (const auto keyword : dataHandler.GetFormArray<RE::BGSKeyword>()) {
            if (!keyword) {
                continue;
            }
            const std::string_view editorId = keyword->formEditorID.c_str();
            std::uint64_t bits = 0;
            for (std::size_t i = 0; i < rules.size(); ++i) {
                const auto matches = [&](const std::string_view id) {
                    return sameText(editorId, id);
                };
                const auto starts = [&](const std::string_view prefix) {
                    return startsWith(editorId, prefix);
                };
                if (std::ranges::any_of(rules[i].keywords, matches) || std::ranges::any_of(rules[i].prefixes, starts)) {
                    bits |= 1ull << i;
                }
            }
            if (bits) {
                groups.emplace(keyword, bits);
            }
        }
        return groups;
    }

    /**
     * Whether an item comes with a legendary effect: a mod of its default template, the one it is added with, on the
     * legendary attach point, as a unique's (Kellogg's Pistol). The template's mods are its data buffer's block 0, as
     * an instance's are (CommonLibF4VR's BGSObjectInstanceExtra::GetIndexData), and TESBoundObject::objectTemplate at
     * 0x30 is checked against f4sevr.
     */
    bool hasLegendaryMod(const RE::TESForm& form, const std::uint16_t legendaryIndex)
    {
        const auto object = form.As<RE::TESBoundObject>();
        if (!object || legendaryIndex == NO_KEYWORD_INDEX) {
            return false;
        }
        const RE::BGSMod::Template::Item* chosen = nullptr;
        for (const auto item : object->objectTemplate.items) {
            if (item && (item->isDefault || !chosen)) {
                chosen = item;
                if (item->isDefault) {
                    break;
                }
            }
        }
        if (!chosen) {
            return false;
        }
        for (const auto& index : chosen->GetBuffer<RE::BGSMod::ObjectIndexData>(0)) {
            const auto mod = RE::TESForm::GetFormByID<RE::BGSMod::Attachment::Mod>(index.objectID);
            if (mod && mod->attachPoint.keywordIndex == legendaryIndex) {
                return true;
            }
        }
        return false;
    }

    /**
     * The groups of the rules that are not keywords alone: a melee weapon and an explosive by its animation type (a
     * keyword misses mods' dummies), a legendary weapon or armor by its default mods, apparel as armor with no rating
     * that is in no armor family, a medicine with the chems, a magazine as a book that adds a perk, a component as the
     * scrap item of a component record.
     */
    std::uint64_t groupsByRule(const RE::TESForm& form, const std::uint64_t byKeyword, const std::unordered_set<const RE::TESForm*>& scrapItems, const std::uint16_t legendaryIndex)
    {
        static const auto weaponsLegendary = groupBit("weapons.legendary");
        static const auto armorLegendary = groupBit("armor.legendary");
        static const auto explosives = groupBit("weapons.explosives");
        static const auto melee = groupBit("weapons.melee");
        static const auto apparel = groupBit("armor.apparel");
        static const auto families = groupsOfType(ItemType::Armor) & ~apparel;
        static const auto chems = groupBit("aid.chems");
        static const auto magazines = groupBit("books.magazines");
        static const auto components = groupBit("misc.components");

        using WeaponType = RE::WEAPON_TYPE;
        switch (form.GetFormType()) {
        case RE::ENUM_FORM_ID::kWEAP: {
            const auto legendary = hasLegendaryMod(form, legendaryIndex) ? weaponsLegendary : 0;
            const auto type = static_cast<const RE::TESObjectWEAP&>(form).weaponData.type.get();
            if (type == WeaponType::kGrenade || type == WeaponType::kMine) {
                return explosives | legendary;
            }
            return (type >= WeaponType::kOneHandSword && type <= WeaponType::kTwoHandAxe ? melee : 0) | legendary;
        }
        case RE::ENUM_FORM_ID::kARMO: {
            const auto legendary = hasLegendaryMod(form, legendaryIndex) ? armorLegendary : 0;
            return ((byKeyword & families) == 0 && static_cast<const RE::TESObjectARMO&>(form).armorData.rating == 0 ? apparel : 0) | legendary;
        }
        case RE::ENUM_FORM_ID::kALCH:
            return (static_cast<const RE::AlchemyItem&>(form).data.flags & AID_MEDICINE) != 0 ? chems : 0;
        case RE::ENUM_FORM_ID::kBOOK: {
            const auto& data = static_cast<const RE::TESObjectBOOK&>(form).data;
            return (data.flags & BOOK_ADDS_PERK) != 0 && data.teaches.perk ? magazines : 0;
        }
        case RE::ENUM_FORM_ID::kMISC:
            return scrapItems.contains(&form) ? components : 0;
        default:
            return 0;
        }
    }

    /**
     * Whether an item can be picked up and kept: not flagged non-playable where its record has the flag, with a model
     * where its record has one (Survival's effects, as Hungry, are aid records with a name and none; armor has its
     * models per body, not this one), not armor only creatures wear, and with a name that has a letter or a digit.
     */
    bool isPlayable(const RE::TESForm& form, const std::string_view name, const RE::BGSKeyword* playerCannotEquip)
    {
        switch (form.GetFormType()) {
        case RE::ENUM_FORM_ID::kWEAP:
            if (static_cast<const RE::TESObjectWEAP&>(form).weaponData.flags.any(RE::WEAPON_FLAGS::kNotPlayable)) {
                return false;
            }
            break;
        case RE::ENUM_FORM_ID::kARMO:
            if ((form.formFlags & ARMOR_NON_PLAYABLE) != 0) {
                return false;
            }
            if (const auto keywords = form.As<RE::BGSKeywordForm>(); playerCannotEquip && keywords && keywords->HasKeyword(playerCannotEquip)) {
                return false;
            }
            break;
        case RE::ENUM_FORM_ID::kAMMO:
            if ((static_cast<const RE::TESAmmo&>(form).data.flags & AMMO_NON_PLAYABLE) != 0) {
                return false;
            }
            break;
        default:
            break;
        }
        if (const auto model = form.As<RE::TESModel>(); model && (!model->GetModel() || model->GetModel()[0] == '\0')) {
            return false;
        }
        return std::ranges::any_of(name, [](const char c) {
            return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || static_cast<unsigned char>(c) >= 0x80;
        });
    }

    struct ScannedType
    {
        RE::ENUM_FORM_ID formType;
        ItemType type;
    };

    constexpr std::array SCANNED_TYPES{ ScannedType{ RE::ENUM_FORM_ID::kWEAP, ItemType::Weapon },
        ScannedType{ RE::ENUM_FORM_ID::kARMO, ItemType::Armor },
        ScannedType{ RE::ENUM_FORM_ID::kAMMO, ItemType::Ammo },
        ScannedType{ RE::ENUM_FORM_ID::kALCH, ItemType::Aid },
        ScannedType{ RE::ENUM_FORM_ID::kBOOK, ItemType::Book },
        ScannedType{ RE::ENUM_FORM_ID::kNOTE, ItemType::Book },
        ScannedType{ RE::ENUM_FORM_ID::kMISC, ItemType::Misc },
        ScannedType{ RE::ENUM_FORM_ID::kKEYM, ItemType::Key } };
}

namespace cheat_tools_vr::areas::items
{
    /**
     * Reads every item of the load order into an index, on the game thread, once the game's data is loaded, as RPS UI
     * Framework's Spawner does on VR: the data handler's form arrays of the item types, leaving out runtime forms, forms
     * with no name or no file, and non-playable ones. A form's plugin is its form ID's (the high byte, or FE and the
     * light plugin's index), named by the file that defines it and ranked by the data handler's own file list, as
     * CommonLibF4VR's compiled collection does not read Daytripper's.
     */
    ItemIndex scanItems()
    {
        const auto dataHandler = RE::TESDataHandler::GetSingleton();
        if (!dataHandler) {
            logger::warn("Items: no data handler, no items read");
            return {};
        }
        const auto start = std::chrono::steady_clock::now();

        // the load order by file name, the active file last
        std::unordered_map<std::string, std::size_t> rankByName;
        for (const auto file : dataHandler->files) {
            if (file && file != dataHandler->activeFile && file->filename[0] != '\0') {
                rankByName.try_emplace(file->filename, rankByName.size());
            }
        }
        if (const auto active = dataHandler->activeFile; active && active->filename[0] != '\0') {
            rankByName.insert_or_assign(active->filename, rankByName.size());
        }

        const auto byKeyword = keywordGroups(*dataHandler);
        const RE::BGSKeyword* playerCannotEquip = nullptr;
        const RE::BGSKeyword* legendaryAttachPoint = nullptr;
        for (const auto keyword : dataHandler->GetFormArray<RE::BGSKeyword>()) {
            if (keyword && sameText(keyword->formEditorID.c_str(), PLAYER_CANNOT_EQUIP)) {
                playerCannotEquip = keyword;
            } else if (keyword && sameText(keyword->formEditorID.c_str(), LEGENDARY_ATTACH_POINT)) {
                legendaryAttachPoint = keyword;
            }
        }
        // the legendary attach point's place among the attach points, in the game's table of typed keywords (VR address
        // library 1095775)
        const std::uint16_t legendaryIndex = legendaryAttachPoint ? RE::BGSKeyword::GetIndexForTypedKeyword(legendaryAttachPoint, RE::KeywordType::kAttachPoint) : NO_KEYWORD_INDEX;
        logger::info("Items: the legendary attach point is {} at {:04X}", legendaryAttachPoint ? "found" : "not found", legendaryIndex);
        std::unordered_set<const RE::TESForm*> scrapItems;
        for (const auto component : dataHandler->GetFormArray<RE::BGSComponent>()) {
            if (component && component->scrapItem) {
                scrapItems.insert(component->scrapItem);
            }
        }

        struct PluginSlot
        {
            ItemPlugin plugin;
            std::size_t rank = 0;
        };

        std::unordered_map<std::uint32_t, std::size_t> slotByKey;
        std::vector<PluginSlot> slots;
        std::vector<ItemEntry> entries;
        std::size_t unranked = 0;
        for (const auto& scanned : SCANNED_TYPES) {
            for (const auto form : dataHandler->formArrays[std::to_underlying(scanned.formType)]) {
                if (!form || (form->formID & 0xFF000000) == RUNTIME_PREFIX) {
                    continue;
                }
                const auto name = RE::TESFullName::GetFullName(*form, false);
                const auto owner = form->GetFile(0);
                if (name.empty() || !owner || owner->filename[0] == '\0' || !isPlayable(*form, name, playerCannotEquip)) {
                    continue;
                }
                const bool light = (form->formID & 0xFF000000) == LIGHT_PREFIX;
                const auto key = light ? LIGHT_PREFIX | ((form->formID & 0x00FFF000) >> 12) : form->formID >> 24;
                auto [slot, inserted] = slotByKey.try_emplace(key, slots.size());
                if (inserted) {
                    const auto rank = rankByName.find(owner->filename);
                    if (rank == rankByName.end()) {
                        ++unranked;
                    }
                    slots.push_back({ .plugin = { .name = gameTextToUtf8(owner->filename), .light = light, .index = static_cast<std::uint16_t>(key & 0xFFF) },
                        .rank = rank == rankByName.end() ? rankByName.size() + slots.size() : rank->second });
                }

                std::uint64_t groups = 0;
                if (const auto keywords = form->As<RE::BGSKeywordForm>()) {
                    keywords->ForEachKeyword([&](RE::BGSKeyword* keyword) {
                        if (const auto it = byKeyword.find(keyword); it != byKeyword.end()) {
                            groups |= it->second;
                        }
                        return RE::BSContainer::ForEachResult::kContinue;
                    });
                }
                groups |= groupsByRule(*form, groups, scrapItems, legendaryIndex);
                groups &= groupsOfType(scanned.type);
                entries.push_back({ .formId = form->formID, .plugin = slot->second, .type = scanned.type, .groups = groups, .name = gameTextToUtf8(name) });
            }
        }

        // the plugins in load order, and each item's plugin by its new place
        std::vector<std::size_t> order(slots.size());
        std::iota(order.begin(), order.end(), std::size_t{ 0 });
        std::ranges::sort(order, {}, [&](const std::size_t slot) {
            return slots[slot].rank;
        });
        std::vector<std::size_t> placeOfSlot(slots.size());
        std::vector<ItemPlugin> plugins;
        for (const auto slot : order) {
            placeOfSlot[slot] = plugins.size();
            plugins.push_back(std::move(slots[slot].plugin));
        }
        for (auto& entry : entries) {
            entry.plugin = placeOfSlot[entry.plugin];
        }

        std::vector<ItemGroupDef> groups;
        for (const auto& rule : groupRules()) {
            groups.push_back({ .id = rule.id, .type = rule.type });
        }
        const auto itemCount = entries.size();
        ItemIndex index(std::move(plugins), std::move(groups), std::move(entries));
        const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        logger::info("Items: read {} items from {} plugins in {:.1f} ms", itemCount, index.plugins().size(), ms);
        for (const auto& plugin : index.plugins()) {
            if (plugin.light) {
                logger::info("Items: light plugin {} at FE {:03X}", plugin.name, plugin.index);
            }
        }
        if (unranked > 0) {
            logger::warn("Items: {} plugins were not in the data handler's file list, listed last", unranked);
        }
        return index;
    }

    /**
     * The editor IDs of a form's keywords, for devbench to check the groups' keywords in the game.
     */
    std::vector<std::string> keywordIds(const RE::TESForm& form)
    {
        std::vector<std::string> ids;
        if (const auto keywords = form.As<RE::BGSKeywordForm>()) {
            keywords->ForEachKeyword([&](RE::BGSKeyword* keyword) {
                ids.emplace_back(keyword->formEditorID.c_str());
                return RE::BSContainer::ForEachResult::kContinue;
            });
        }
        return ids;
    }
}
