#pragma once

#include "Config.h"
#include "ModBase.h"

namespace cheat_tools_vr
{
    class CheatToolsVR : public ModBase
    {
    public:
        // 64 bytes of trampoline: the main loop, the overlays' player-space pass and the scene depth capture take 14 each
        CheatToolsVR()
            : ModBase(Settings(Version::PROJECT, Version::NAME, &g_config, 64, true))
        {}

    protected:
        virtual void onModLoaded(const F4SE::LoadInterface* f4SE) override;
        virtual void onGameLoaded() override;
        virtual void onGameSessionLoaded() override;
        virtual void onFrameUpdate() override;
    };

    // The mod's one instance: constructing it sets f4cf::g_mod, which the F4SE exports call
    inline CheatToolsVR g_cheatToolsVR;
}
