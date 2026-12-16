#pragma once

#include "UI/Repair/Workbench/Bench.h"

#include "hxef/Plugin.h"

// What the bench says about the item it shows: vanilla's REPAIR, MEND or
// RENAME on T while REPAIR and MEND are on the RENAME key, see OwnKey.h, and
// whether the CURRENT MODS heading stays. Private to this folder.
namespace Workbench
{
	// Says what the bench is looking at: whether vanilla's hint on T offers
	// REPAIR or RENAME, through the movie's allowRepair, and whether the
	// CURRENT MODS heading still applies. Both follow the item, so both are
	// written wherever it or its condition changes, and NEC's own hint is
	// decided again, see OwnKey::Moved. In a Pip-Boy inspect while
	// iPipboyRepair is 1 or 2 it hands over to Inspect::Decide, see
	// Inspect.h. T offers RENAME on every item while workbench repairs are
	// off, see BenchRepairs, or while REPAIR has a key of its own.
	void Announce(RE::ExamineMenu* a_menu, const Selection& a_selection);

	// Gives vanilla's REPAIR hint on T its word on every bar the menu has:
	// MEND over an item worn so little that repairing it is free, REPAIR
	// otherwise. Called as the buttons redraw with the flag up, when the bar
	// is sure to hold vanilla's hint.
	void Label(RE::ExamineMenu* a_menu, const Selection& a_selection);

	// Writes the word Label last chose again on the engine's list of the
	// bench showing a_movie, since a movie can hand its bar a fresh list of
	// the same buttons later. Does nothing before Label has chosen a word on
	// this movie, or while repairs are off, so the vanilla REPAIR stands.
	// Called every frame.
	void Relabel(Scaleform::GFx::Movie& a_movie);

	// Forgets the word, for a new bench movie.
	void ForgetWord();
}
