#pragma once

#include <atomic>

#include "Resources.h"
#include "common/CommonUtils.h"
#include "config/ConfigBase.h"
#include "vrcf/VRControllersManager.h"

namespace cheats_tools
{
    static const auto BASE_MOD_PATH = BASE_PATH + "\\" + std::string(Version::PROJECT);
    static const auto CONFIG_PATH = BASE_MOD_PATH + "\\" + std::string(Version::PROJECT) + ".toml";

    /**
     * The mod's config: data/config/CheatsToolsFO4VR.toml, embedded as the default and reloaded live from the user's copy.
     */
    class Config : public ConfigBase
    {
    public:
        Config()
            : ConfigBase(Version::PROJECT, CONFIG_PATH, IDR_CONFIG)
        {}

        // [Panel]: how large the panel is and how far in front of the player it opens
        float panelScale = 6.0f;
        float panelDistance = 160.0f;

        // Back on the hand that points at the panel, the hold that moves it, and the binding that puts it in front again
        vrcf::InputBinding backBinding;
        vrcf::InputBinding moveBinding;
        vrcf::InputBinding recenterBinding;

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
