#include "GameConsole.h"

#include <format>

namespace cheat_tools_vr::areas::developer::console
{
    /**
     * The console's selected reference, as the status line and devbench show it: its base object's name and its own
     * form ID, or empty while none is selected. Read through RE::Console::GetPickRef (the VR address library's 170742,
     * 0x5B3CC50, seen to follow `prid` in the game) and the handle's smart pointer. Game thread.
     */
    std::string selectedReference()
    {
        const auto ref = RE::Console::GetPickRef().get();
        if (!ref) {
            return {};
        }
        const auto base = ref->GetObjectReference();
        const auto name = base ? RE::TESFullName::GetFullName(*base) : std::string_view();
        return name.empty() ? std::format("0x{:08X}", ref->GetFormID()) : std::format("{} (0x{:08X})", name, ref->GetFormID());
    }
}
