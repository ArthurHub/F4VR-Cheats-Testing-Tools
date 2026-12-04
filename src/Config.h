#pragma once

#include <atomic>
#include <filesystem>

#include "Resources.h"
#include "core/common/CommonUtils.h"
#include "core/config/ConfigBase.h"
#include "ui/FlatPlacement.h"
#ifdef ENABLE_FALLOUT_VR
#include "vr/input/VRControllersManager.h"
#endif

namespace cheats_tools
{
    /**
     * The mod's folder under Mods_Config, beside its config file, where its own files go (favorites, bookmarks, lists).
     */
    inline const std::filesystem::path& modFolder()
    {
        static const std::filesystem::path folder = std::filesystem::path(config::modsConfigPath()) / Version::PROJECT;
        return folder;
    }

    /**
     * The mod's config: data/config/CheatsToolsFO4.toml, which both games embed as the default, each reading its own keys,
     * and reloaded live from the user's copy, each game's in its own folder.
     */
    class Config : public ConfigBase
    {
    public:
        Config()
            : ConfigBase(Version::PROJECT, IDR_CONFIG)
        {}

#ifdef ENABLE_FALLOUT_VR
        // [Panel]: how large the panel is and how far in front of the player it opens
        float panelScale = 6.0f;
        float panelDistance = 160.0f;

        // Back on the hand that points at the panel, the hold that moves it, and the binding that puts it in front again
        input::InputBinding backBinding;
        input::InputBinding moveBinding;
        input::InputBinding recenterBinding;
#else
        // [Panel]: the panel's window on the screen, as shares of it, and its text size, which a drag of the window writes
        ui::FlatPanelShares flatPanel;

        void saveFlatPanel(const ui::FlatPanelShares& shares);
#endif

        // [Console]: the console runs in a Survival save, and the game's console is allowed there for the session
        bool consoleInSurvival = false;

        // [Player]: Player » Character's SPECIAL go up to 11, else to 99
        bool specialCapAt11 = true;

        // [Items]: how many magazines of its ammo a weapon added from the panel comes with, 0 for none
        int magazinesWithWeapon = 5;
        // [Items]: the browser lists one item of each name, leaves out mods' data records and quest items, and shows
        // names without the sorting tags an item-sorting mod puts before them
        bool collapseSameNames = true;
        bool hideDataItems = true;
        bool hideSortingTags = true;
        // [Items]: the browser lists only the weapons and armor a leveled list gives, a container or an NPC holds or a recipe makes, as the player
        // gets them
        bool obtainableOnly = true;

        // [Actors]: Actors » Spawn lists one NPC of each name in a source and a type, the leveled one first, then the first in
        // load order
        bool oneNpcOfEachName = true;

        // [Debug]: Developer » Session has the test switch, which only writes to the log
        bool showTestSwitch = false;

        // set by every load, which the panel takes on the game thread before its next frame
        std::atomic_bool panelChanged = false;

    protected:
        virtual void loadConfigInternal(const toml::table& config) override;
    };

    inline Config g_config;
}
