#pragma once

#include "hxef/Plugin.h"

// REPAIR and MEND on a key of their own at the weapons and armor bench: C on
// a keyboard and LB on a pad, the trader's REPAIR key, last on the bar, so T,
// Y on a pad, stays vanilla's RENAME on every item. The hint is NEC's own, see
// UI/Repair/RepairHint.h, and joins only the bar's list for the bench's item
// list, the one holding RENAME, so the mod slots, the mods and the components
// never show it. It shows over a worn item while the bench repairs and reads
// MEND where the repair is free.
//
// The shared key stands in for it: vanilla's REPAIR on the RENAME key, raised
// by allowRepair, see Announce in Label.h. It does while bRepairOnRenameKey is
// on, while the key place is left to another mod, and on a bench whose movie
// refuses the hint, or where no bar takes it within RepairHint::MOST_FRAMES
// frames of a highlighted stack. Until then T renames. Private to this folder.
namespace Workbench::OwnKey
{
	// Says in NEC.log where REPAIR and MEND sit as the settings stand.
	// a_keyed says whether NEC patches the key place, read from what the
	// patch call returned, see Inspect::Install.
	void Say(bool a_keyed);

	// Forgets the last bench, for a new bench movie.
	void Forget();

	// Whether REPAIR and MEND are on the RENAME key at the bench now.
	[[nodiscard]] bool SharedKey();

	// The highlight moved or the item changed, so the next frame decides
	// again. The decision walks the movie, and a UI replacer can switch
	// through every stack in 1 frame, so it runs at most once a frame.
	void Moved();

	// Called every frame by the bench movie's listener, see Display.cpp.
	// Decides after a move, while the hint waits for a bar, and each frame
	// for a while after it first joins one, since a UI replacer can hand its
	// bar a fresh list without it once its own settings load. Does nothing at
	// any other station or in an inspect.
	void OnFrame(Scaleform::GFx::Movie& a_movie);

	// Whether a press of the key on a_menu is NEC's: a weapons or armor bench
	// that repairs with its own key, the hint shown on a bar that shows, no
	// box up and nobody typing, in vanilla's rename box or in a UI
	// replacer's search box.
	[[nodiscard]] bool Takes(RE::ExamineMenu& a_menu);

	// The key, a_byKey, or a click on the hint: the bench's press on the
	// item highlighted, see BenchPress, decided again first.
	void Press(RE::ExamineMenu& a_menu, bool a_byKey);
}
