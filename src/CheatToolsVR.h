#pragma once

#include "Config.h"
#include "ModBase.h"
#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"

namespace cheat_tools_vr
{
    class CheatToolsVR : public ModBase
    {
    public:
        // 64 bytes of trampoline: the main loop, the overlays' player-space pass and the scene depth capture take 14 each
        CheatToolsVR()
            : ModBase(Settings(Version::PROJECT, Version::NAME, &g_config, 64, true))
        {}

        [[nodiscard]] actions::ActionRegistry& actionRegistry()
        {
            return _actionRegistry;
        }

        [[nodiscard]] actions::SessionTracker& sessionTracker()
        {
            return _sessionTracker;
        }

    protected:
        virtual void onModLoaded(const F4SE::LoadInterface* f4SE) override;
        virtual void onGameLoaded() override;
        virtual void onGameSessionLoaded() override;
        virtual void onFrameUpdate() override;

    private:
        // every operation of the mod, which the panel and devbench run; the tracker follows its runs, so it comes after
        actions::ActionRegistry _actionRegistry;
        actions::SessionTracker _sessionTracker{ _actionRegistry };
    };

    // The mod's one instance: constructing it sets f4cf::g_mod, which the F4SE exports call
    inline CheatToolsVR g_cheatToolsVR;
}
