#pragma once

#include "Config.h"
#include "ModBase.h"
#include "actions/ActionRegistry.h"
#include "actions/SessionTracker.h"
#include "game/GamePanel.h"
#include "ui/ToolPanel.h"

namespace cheat_tools_vr
{
    class CheatToolsVR : public ModBase
    {
    public:
        CheatToolsVR()
            : ModBase(settings())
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
        static Settings settings();

        virtual void onModLoaded(const F4SE::LoadInterface* f4SE) override;
        virtual void onGameLoaded() override;
        virtual void onGameSessionLoaded() override;
        virtual void onFrameUpdate() override;

    private:
        // every operation of the mod, which the panel and devbench run; the tracker follows its runs, so it comes after
        actions::ActionRegistry _actionRegistry;
        actions::SessionTracker _sessionTracker{ _actionRegistry };

        // the panel, game-free, and the host that puts it in the world
        ui::ToolPanel _toolPanel{ _actionRegistry, _sessionTracker };
        GamePanel _gamePanel{ _toolPanel };
    };

    // The mod's one instance: constructing it sets f4cf::g_mod, which the F4SE exports call
    inline CheatToolsVR g_cheatToolsVR;
}
