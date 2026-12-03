#include "EmbeddedStrings.h"

#include "Resources.h"
#include "Strings.h"
#include "core/common/CommonUtils.h"

namespace cheats_tools::strings
{
    /**
     * Fills `g_strings` with the English texts embedded in the DLL (`data/strings/CheatsToolsFO4_en.txt`). On flat, the
     * texts of its own (`CheatsToolsFO4_flat_en.txt`) are read first, as the first text of a key is kept: they take the
     * place of the VR ones of the same keys. Called once at load, before anything shows a text.
     */
    void loadEmbeddedStrings()
    {
#ifndef ENABLE_FALLOUT_VR
        if (const auto flat = common::getEmbeddedResourceAsStringIfExists(IDR_STRINGS_FLAT)) {
            g_strings.addFile(*flat);
        } else {
            logger::error("The embedded flat texts are not found: the panel shows VR's");
        }
#endif
        const auto file = common::getEmbeddedResourceAsStringIfExists(IDR_STRINGS);
        if (!file) {
            logger::error("The embedded texts are not found: the panel shows their keys");
            return;
        }
        g_strings.addFile(*file);
        logger::info("Loaded {} texts", g_strings.size());
    }
}
