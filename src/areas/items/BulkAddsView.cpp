#include "BulkAddsView.h"

#include "BulkActions.h"
#include "imgui/controls/Panes.h"
#include "imgui/controls/Rows.h"
#include "imgui/controls/Text.h"
#include "strings/Strings.h"
#include "ui/Drawing.h"
#include "ui/Rows.h"

using cheats_tools::strings::g_strings;

namespace
{
    namespace controls = f4cf::imgui::controls;
    using cheats_tools::ui::colors;

    // the keys of the rows that are not one action's own: their targets
    constexpr auto AMMO_HELD_KEY = "items.addAmmo.held";
    constexpr auto AMMO_CARRIED_KEY = "items.addAmmo.carried";

    /**
     * The params of an action that takes only an amount, as `count`.
     */
    std::function<cheats_tools::actions::ParamValues(int)> countParam()
    {
        return [](const int amount) {
            return cheats_tools::actions::ParamValues{ { "count", amount } };
        };
    }

    /**
     * The params of an action that takes none.
     */
    std::function<cheats_tools::actions::ParamValues(int)> noParams()
    {
        return [](int) {
            return cheats_tools::actions::ParamValues{};
        };
    }
}

namespace cheats_tools::areas::items
{
    /**
     * The page's sections top to bottom, each with its heading and its rows, those the search finds while it has a
     * query, a section with none of them left out.
     */
    std::optional<ui::PointedRow> BulkAddsView::draw(const float width, [[maybe_unused]] const float height)
    {
        std::optional<ui::PointedRow> pointed;

        const std::array crafting{ Row{ .key = ADD_COMPONENTS,
            .label = g_strings.get("action.items.addComponents"),
            .help = g_strings.get("action.items.addComponents.help"),
            .stops = COMPONENT_STOPS,
            .actionId = ADD_COMPONENTS,
            .params = countParam() } };
        drawSection(g_strings.get("items.bulk.section.crafting"), crafting, width, pointed);

        const std::array capsKeys{
            Row{ .key = ADD_CAPS,
                .label = g_strings.get("action.items.addCaps"),
                .help = g_strings.get("action.items.addCaps.help"),
                .stops = CAPS_STOPS,
                .actionId = ADD_CAPS,
                .params = countParam() },
            Row{ .key = ADD_KEYS, .label = g_strings.get("action.items.addKeys"), .help = g_strings.get("action.items.addKeys.help"), .actionId = ADD_KEYS, .params = noParams() }
        };
        drawSection(g_strings.get("items.bulk.section.capsKeys"), capsKeys, width, pointed);

        const std::array magazines{ Row{ .key = ADD_MAGAZINES,
                                        .label = g_strings.get("action.items.addMagazines"),
                                        .help = g_strings.get("action.items.addMagazines.help"),
                                        .actionId = ADD_MAGAZINES,
                                        .params = noParams() },
            Row{ .key = ADD_BOBBLEHEADS,
                .label = g_strings.get("action.items.addBobbleheads"),
                .help = g_strings.get("action.items.addBobbleheads.help"),
                .actionId = ADD_BOBBLEHEADS,
                .params = noParams() } };
        drawSection(g_strings.get("items.bulk.section.magazines"), magazines, width, pointed);

        const auto ammoParams = [](const char* weapons) {
            return [weapons](const int amount) {
                return actions::ParamValues{ { "weapons", std::string(weapons) }, { "magazines", amount } };
            };
        };
        const std::array ammo{ Row{ .key = AMMO_HELD_KEY,
                                   .label = g_strings.get("items.bulk.ammoHeld"),
                                   .help = g_strings.get("items.bulk.ammoHeld.help"),
                                   .stops = MAGAZINE_STOPS,
                                   .actionId = ADD_AMMO,
                                   .params = ammoParams(AMMO_HELD) },
            Row{ .key = AMMO_CARRIED_KEY,
                .label = g_strings.get("items.bulk.ammoCarried"),
                .help = g_strings.get("items.bulk.ammoCarried.help"),
                .stops = MAGAZINE_STOPS,
                .actionId = ADD_AMMO,
                .params = ammoParams(AMMO_CARRIED) } };
        drawSection(g_strings.get("items.bulk.section.ammo"), ammo, width, pointed);

        const auto& read = kits();
        const auto kitList = kitRows();
        if (_query.empty() || std::ranges::any_of(kitList, [this](const Row& row) {
                return matches(row.label);
            })) {
            drawSection(g_strings.get("items.bulk.section.kits"), kitList, width, pointed);
            if (_query.empty() && !read.error.empty()) {
                drawMuted(g_strings.format("items.bulk.kitsError", read.error), width);
            } else if (_query.empty() && kitList.empty()) {
                drawMuted(g_strings.get("items.bulk.noKits"), width);
            }
        }
        return pointed;
    }

    /**
     * Keeps the panel's query, so the page shows only the rows whose names it finds, and answers how many, which the
     * area list counts.
     */
    std::size_t BulkAddsView::search(const search::SearchQuery& query)
    {
        _query = query;
        if (query.empty()) {
            return 0;
        }
        std::size_t count = 0;
        for (const auto* key : { "action.items.addComponents",
                 "action.items.addCaps",
                 "action.items.addKeys",
                 "action.items.addMagazines",
                 "action.items.addBobbleheads",
                 "items.bulk.ammoHeld",
                 "items.bulk.ammoCarried" }) {
            count += matches(g_strings.get(key)) ? 1 : 0;
        }
        for (const auto& row : kitRows()) {
            count += matches(row.label) ? 1 : 0;
        }
        return count;
    }

    /**
     * Opened, the page reads the kits again, so a change of the file shows.
     */
    void BulkAddsView::shown(bool)
    {
        _kits.reset();
    }

    /**
     * Whether the search keeps a row by its name: every row while it has no query.
     */
    bool BulkAddsView::matches(const std::string& label) const
    {
        return _query.empty() || search::matchesName(_query, search::FoldedName(label));
    }

    /**
     * A section's heading and its rows the search keeps, nothing where it keeps none.
     */
    void BulkAddsView::drawSection(const std::string& heading, const std::span<const Row> rows, const float width, std::optional<ui::PointedRow>& pointed)
    {
        if (!_query.empty() && std::ranges::none_of(rows, [this](const Row& row) {
                return matches(row.label);
            })) {
            return;
        }
        controls::sectionHeading(heading, ImGui::GetCursorScreenPos().x + width);
        for (const auto& row : rows) {
            if (matches(row.label)) {
                if (auto rowPointed = drawRow(row, width)) {
                    pointed = std::move(rowPointed);
                }
            }
        }
    }

    /**
     * A row at the cursor: the action row with its amount control or its button, the search's matches underlined. A
     * press runs its action through the host with the params for the amount, and keeps the result with the row.
     */
    std::optional<ui::PointedRow> BulkAddsView::drawRow(const Row& row, const float width)
    {
        auto& result = _results[row.key];
        const auto found = [&] {
            std::vector<controls::TextRange> ranges;
            if (!_query.empty()) {
                for (const auto& range : search::matchRanges(_query, row.label)) {
                    ranges.push_back({ .begin = range.begin, .end = range.end });
                }
            }
            return ranges;
        }();
        const auto drawn = ui::drawActionRow(ImGui::GetCursorScreenPos(),
            width,
            { .key = row.key,
                .label = row.label,
                .stops = row.stops,
                .buttonText =
                    [hasAmount = !row.stops.empty()](const int amount) {
                        return hasAmount ? g_strings.format("items.add.button", amount) : g_strings.get("items.bulk.add");
                    },
                .enabled = row.enabled,
                .mark = result.mark(),
                .found = found },
            _stops[row.key]);
        if (drawn.pressed) {
            result.set(_host.run(row.actionId, row.params(*drawn.pressed)));
        }
        result.follow(drawn.hovered);
        if (drawn.onStar) {
            return ui::favoritePointed();
        }
        if (drawn.hovered) {
            ui::PointedRow pointed{ .text = row.label, .help = row.help };
            result.tell(pointed);
            return pointed;
        }
        return std::nullopt;
    }

    /**
     * A row for each kit of the kits file, in its order: its name, and how many items it adds in its help.
     */
    std::vector<BulkAddsView::Row> BulkAddsView::kitRows()
    {
        std::vector<Row> rows;
        for (const auto& kit : kits().kits) {
            rows.push_back({ .key = "kit:" + kit.name,
                .label = kit.name,
                .help = g_strings.format("items.bulk.kit.help", kit.items.size()),
                .actionId = ADD_KIT,
                .params = [name = kit.name](int) {
                    return actions::ParamValues{ { "kit", name } };
                } });
        }
        return rows;
    }

    /**
     * The kits, read from the host the first time they are asked for after the page opens.
     */
    const KitsRead& BulkAddsView::kits()
    {
        if (!_kits) {
            _kits = _host.kits ? _host.kits() : KitsRead{};
        }
        return *_kits;
    }

    /**
     * A text in the muted color, wrapped to the width, as an empty section's line.
     */
    void BulkAddsView::drawMuted(const std::string& text, const float width) const
    {
        const std::array pieces{ controls::TextPiece{ .text = text, .color = colors().muted } };
        const auto pos = ImGui::GetCursorScreenPos();
        const float height =
            controls::drawWrappedText(pieces, controls::TextAlign::Left, ImVec2(pos.x + controls::headingTextInset(), pos.y), width - controls::headingTextInset());
        ImGui::Dummy(ImVec2(width, height));
    }
}
