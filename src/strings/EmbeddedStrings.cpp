#include "EmbeddedStrings.h"

#include "Resources.h"
#include "Strings.h"
#include "core/common/CommonUtils.h"

namespace cheats_tools::strings
{
    /**
     * Fills `g_strings` with the English texts embedded in the DLL (`data/strings/CheatsToolsFO4_en.txt`). Called once at
     * load, before anything shows a text.
     */
    void loadEmbeddedStrings()
    {
        const auto file = common::getEmbeddedResourceAsStringIfExists(IDR_STRINGS);
        if (!file) {
            logger::error("The embedded texts are not found: the panel shows their keys");
            return;
        }
        g_strings.addFile(*file);
        logger::info("Loaded {} texts", g_strings.size());
    }
}
