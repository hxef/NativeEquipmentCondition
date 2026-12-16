#pragma once

#include "Condition/Condition.h"

#include "hxef/Plugin.h"

#include <string>
#include <vector>

// Where a weapon or a piece of armor came from and who carries it. A purely
// random condition makes every raider's gun as worn as every Courser's. Fallout
// 3 wrote a health onto each leveled list entry by hand. Naming factions here
// would be wrong the moment a faction mod appears, so the ranking is read from
// the load order instead, from what a faction's gear is worth and how much
// armor it gives its members. A well funded faction is given good weapons.
//
// 2 halves, measured separately. Supply is how good the gear is that the item
// came from: the engine stamps the leveled list a spawned item came from into
// an ExtraLeveledItem before it reaches any inventory, and averaging what that
// list's weapons are worth, ranked against every other weapon list in the load
// order, puts raider pipe lists near the bottom and Institute lists at the top.
// Armor lists are ranked the same way against each other, by what their armor
// sells for. Care is how well the owner keeps their gear: the armor their base
// form is given, outfit and own inventory together, ranked the same way. Power
// armor has no rating to add up, so a character given one counts as the best
// equipped there is. A unique or protected character gets a boost on top, and
// an essential one's gear arrives new, see SpawnCondition.
//
// The 2 are multiplied. Supply is a ceiling and care is how far below it the
// weapon has fallen, so a raider who looted a Gauss rifle still carries a worn
// one. Reading the gun's own value would say the opposite.
//
// Only the outermost list is recorded, so a gun from a list everybody shares
// counts as nothing in particular. Nothing is recorded for a console additem, a
// quest reward or a vendor restock, and there the owner is the only half. A gun
// on a table has no list either, so the place it lies in stands in unless
// fLootAreaEffect is off, see Area.h. Values are read from records, not
// copies, so mods are not counted. A half that cannot be measured counts as
// the middle.
//
// Supply.cpp is the supply half, Care.cpp the care half, Area.cpp where a
// place sits, Rank.h where a measurement ranks against the rest, and Supply.h,
// Care.h and Area.h what each shares with Provenance.cpp.
namespace Provenance
{
	// Reads every leveled list and outfit in the load order and ranks each
	// against the rest. Runs every time game data has loaded.
	void Load();

	// Forgets everything Load and MeasureAgain measured.
	void Unload();

	// Ranks every leveled list and character again, as Load does, at every
	// save load, new game and coc from the main menu, and swaps the new
	// ranking in whole. A list counts without what a script added to it, and a
	// character whose outfit a script changed is measured by the outfit the
	// last measure counted. Returns what moved, for main.cpp's line.
	[[nodiscard]] std::vector<std::string> MeasureAgain();

	// Builds the areas or drops them as fLootAreaEffect turns on or off, and
	// says so in NEC.log. The MCM page calls it as the slider moves, and any
	// other move changes nothing here. Dropped areas are freed at once. Both
	// halves stay as they were measured.
	void FollowAreaEffect();

	// A half that could not be measured. Different from a measured 0, which is
	// the poorest thing in the load order.
	inline constexpr float UNMEASURED = -1.0F;

	// What is known about one item arriving in one inventory.
	struct Origin
	{
		// How good the gear is that this item came from, from 0 for the poorest
		// source in the load order to 1 for the richest.
		float supply{ UNMEASURED };

		// How well the owner keeps their equipment, on the same scale.
		float care{ UNMEASURED };

		// Where the 2 halves were read from, for the trace log. Empty when the
		// half beside it is UNMEASURED. pipeline is the list's form ID, or the
		// cell's when its area stood in. The list is an ID and not a form, since
		// the ID is what the engine stamped and all the log prints, and looking
		// the form up would take a locked table lookup on a loader thread for
		// every spawn.
		RE::TESFormID pipeline{ 0 };

		// Whoever owns the inventory, when that is a character. Set even when
		// care failed, so the log can tell a character this failed on from an
		// inventory with no owner.
		const RE::TESForm* keeper{ nullptr };

		// The middle of the band this item spawns in. An unmeasured half
		// counts as the middle of its scale, so one half missing pulls the
		// answer halfway to the plain average.
		[[nodiscard]] float Centre() const;
	};

	// The lowest and highest Centre can return, the poorest source in the
	// poorest hands and the richest in the best, for the startup line.
	[[nodiscard]] float LowestCentre();
	[[nodiscard]] float HighestCentre();

	// Both halves for one stack on its way into one inventory, by its extra
	// data list, a_kind saying which scale the supply half reads. a_cell is
	// the cell a world item lies in, nullptr for anything else. Before Load
	// has run both come back UNMEASURED, and with a list whose owner is not a
	// character the care half does.
	[[nodiscard]] Origin Of(const RE::BGSInventoryList& a_list, const RE::ExtraDataList* a_extra, Condition::Kind a_kind, const RE::TESObjectCELL* a_cell = nullptr);
}
