#include "CheatToolsVR.h"

#include "devbench/DevBench.h"
#include "strings/EmbeddedStrings.h"

// F4SE asks for the plugin's name and version
extern "C" DLLEXPORT bool F4SEAPI F4SEPlugin_Query(const F4SE::QueryInterface* a_f4se, F4SE::PluginInfo* a_info)
{
    return g_mod->onF4SEPluginQuery(a_f4se, a_info);
}

// F4SE loads the plugin: the framework sets up logging and the config, then calls onModLoaded
extern "C" DLLEXPORT bool F4SEAPI F4SEPlugin_Load(const F4SE::LoadInterface* a_f4se)
{
    return g_mod->onF4SEPluginLoad(a_f4se);
}

namespace cheat_tools_vr
{
    /**
     * F4SE load, before the game's data loads: register Papyrus functions and install hooks, and describe the mod to its
     * devbench tool.
     */
    void CheatToolsVR::onModLoaded(const F4SE::LoadInterface*)
    {
        strings::loadEmbeddedStrings();

        // an agent picks the mod's tool by this line: name the actions as they land
        devbench::setToolDescription("CheatToolsVR (Cheats and Testing Tools VR): cheats and test tools for the running game; no actions yet");
    }

    /**
     * Once, when the game finishes loading: set up what lives for the whole run, such as the VR UI.
     */
    void CheatToolsVR::onGameLoaded()
    {
        // noop
    }

    /**
     * On a new game and on every save load: reset the state of the session before. The mod's cheats are off after a
     * load, and what the game saved is its own, so nothing tracked carries over.
     */
    void CheatToolsVR::onGameSessionLoaded()
    {
        _sessionTracker.clear();
    }

    /**
     * Every frame, from the game's main loop.
     */
    void CheatToolsVR::onFrameUpdate()
    {
        const auto player = RE::PlayerCharacter::GetSingleton();
        if (!player || !player->loadedData) {
            logger::sample(3000, "no player data - noop");
            return;
        }
    }
}
