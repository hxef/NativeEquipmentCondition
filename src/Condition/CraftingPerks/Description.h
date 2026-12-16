#pragma once

#include "Core/Plugin.h"

// Adds NEC's lines to each rank's perk description, and keeps what the
// Pip-Boy perks page was given. Private to this folder.
namespace CraftingPerks
{
	// Patches the 2 places a perk's own words are read for the screen.
	void InstallDescriptions();

	// Forgets what the Pip-Boy perks page was given, at Unload.
	void ForgetPipboy();
}
