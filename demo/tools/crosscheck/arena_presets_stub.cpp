// SPDX-License-Identifier: MIT
// The crosscheck links Valve.cpp, whose constructor installs Resolume's bundled
// presets. The installer (source/ArenaPresets.cpp) carries the preset XML that
// CMake embeds, and it writes nothing outside Resolume anyway: this stands in
// for it so printer.cpp links without the embed.
#include "ArenaPresets.h"

namespace stoatworks
{
namespace arena_presets
{
void installBundled( LogFn ) {}
} // namespace arena_presets
} // namespace stoatworks
