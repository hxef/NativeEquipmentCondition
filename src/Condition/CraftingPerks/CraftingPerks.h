#pragma once

#include "Condition/Materials/Materials.h"

#include "hxef/Plugin.h"

#include <optional>
#include <span>
#include <string>
#include <vector>

// Which crafting perk prices the repair of a weapon or a piece of armor, and
// which rank of it the player has. Gun Nut unlocks ballistic mods, Science
// energy, Blacksmith melee, Armorer armor, and a load order may add more.
// Someone who can build a better receiver can also fix a worn gun for less, so
// a repair falls from 2 times the item's components as the player takes more
// ranks. The top rank takes off iPerkComponentDiscount, half by default, and
// each rank an equal share of it. Every rank's description gets a line saying
// how much it takes off: at 50, 13% 25% 38% 50% on a 4 rank perk and 17% 33%
// 50% on a 3 rank one. Each rank's description also says from which condition
// the repair lock lets a repair that takes components start with that rank.
//
// One repair is priced by one perk, chosen by counting components. A bill has
// one line per component per recipe, and every recipe names the perk that
// unlocks its part, so the perk behind the most component units prices the
// whole repair. A combat rifle with a Science scope stays Gun Nut, a few units
// of glass against 160 of Gun Nut parts. Components are counted, not mods, so a
// sling cannot outweigh a receiver. Rebuilding a gun with parts of a cheaper
// perk gains nothing, since the bench opens no mod slot below full condition.
//
// An item whose bill names no perk, the Cryolator, the pool cue or a pack with
// no recipes, falls back on its kind: the perk behind most of the mods that
// kind can take, matched through attach points, which a mod and the item it
// goes on both name with the same keywords. In the game as it ships, Gun Nut
// wins guns, Blacksmith every melee kind, and Armorer armor, which counts as
// one kind. A slot nothing offers is skipped. A perk from another mod wins
// once its recipes outnumber the others, and Demolition Expert never wins,
// since it only unlocks grenades and mines.
//
// A ladder is a perk and all its ranks, read the way the game reads it: each
// rank is a separate perk record, linked in a ring by next, so Gun Nut 4 points
// back to Gun Nut 1. The first rank asks for the lowest level, and the player's
// rank is the last one in the ring they have. A rebuilt weapon's kind is read
// from its instance data.
//
// Ladder.cpp walks a ring of ranks, Recipes.cpp reads which perks a recipe
// needs and what kind a weapon is, Perks.cpp reads every recipe into the gates
// and fallbacks, and Description.cpp adds the line to the perk page.
namespace CraftingPerks
{
	// Patches the perk descriptions, so every rank says how much it takes off a
	// repair.
	void Install();

	// Reads every recipe and works out which perk each kind of weapon, and
	// armor, falls back on. Runs after Materials::Load, which reads the same
	// recipes.
	void Load();

	// Forgets every perk and recipe Load and MeasureAgain found.
	void Unload();

	// Reads every recipe again, as Load does, at every save load, new game and
	// coc from the main menu, and swaps the new gates in whole. A recipe's list
	// counts without what a script added to it. Returns what moved, for
	// main.cpp's line.
	[[nodiscard]] std::vector<std::string> MeasureAgain();

	// Takes the workbench's check, so a rank's line shows only while the
	// bench repairs, the one place the discount is given. Workbench::Install
	// hands it over, since this layer cannot include UI.
	void SetBench(bool (*a_repairs)());

	// Takes the repair lock's rule for 1 rank, so each rank's line says where
	// its repairs can start: the condition from which a repair that needs the
	// perk can start with that rank held, in tenths of the number an item's
	// card shows, such as 875 for 87.5%, 0 for any, or nothing while the lock
	// holds nothing back. Workbench/Lock.h answers it, and Workbench::Install
	// hands it over, since this layer cannot include UI.
	void SetLock(std::optional<std::uint32_t> (*a_opensFrom)(std::uint32_t a_rank, std::uint32_t a_ranks, std::uint32_t a_highest));

	// Writes NEC's lines again into the descriptions the Pip-Boy keeps from
	// the last save load, after a setting that changes them moved, so its
	// perks page shows them at the next open. The level up chart asks fresh
	// each time. Run on the main thread, from the MCM page's follow ups.
	void RetellPipboy();

	// NEC's line for a_rank, as the perk chart's hook adds it after the rank's
	// own words, or nothing: while bNecOn is off or the bench does not
	// repair, and for a rank NEC tells nothing. For a menu that reads a rank's
	// words itself, so they never pass the hook, see UI/PerkChart.cpp.
	[[nodiscard]] std::string LineFor(const RE::BGSPerk& a_rank);

	// What repairing a broken item costs with no rank of the perk, as a
	// multiple of its components. 2, so a broken gun is better scrapped than
	// repaired, and keeping a gun in shape is always cheaper than buying it
	// back.
	inline constexpr float UNSKILLED_MULTIPLE = 2.0F;

	// What the same repair costs at the perk's top rank: UNSKILLED_MULTIPLE
	// less iPerkComponentDiscount, so 1 copy of its components at 50, the
	// default, 0.02 at 99 and 2 at 0. The multiple falls in equal steps across
	// the ranks, so each of 4 ranks takes a quarter of the difference.
	[[nodiscard]] float SkilledMultiple();

	// Which perk covers one item and where the player stands on it.
	struct Standing
	{
		// The first rank of the perk, or nothing where no perk covers this
		// item, which only happens in a load order with no mod recipes.
		const RE::BGSPerk* perk{ nullptr };

		// How many ranks the player holds, and how many there are.
		std::uint32_t rank{ 0 };
		std::uint32_t ranks{ 0 };

		// The highest rank of the perk the recipes behind the item's parts
		// ask for, 0 where none asks one or the perk came from the kind. A
		// Combat Rifle with the Powerful Automatic Receiver asks Gun Nut 4.
		// The repair lock reads it, see Workbench/Lock.h.
		std::uint32_t asked{ 0 };

		// True where the perk came from the item's kind and not from its
		// parts.
		bool fromKind{ false };

		// The share of the perk's ranks the player holds, 0 to 1, and 0 with no
		// perk at all.
		[[nodiscard]] float Share() const
		{
			return ranks > 0 ? static_cast<float>(rank < ranks ? rank : ranks) /
			                       static_cast<float>(ranks)
			                 : 0.0F;
		}

		// The name the player knows it by, for the log.
		[[nodiscard]] std::string Name() const;
	};

	// Which perk prices one weapon or piece of armor, from a_bill, its list of
	// components: the perk behind the most component units wins. An empty bill,
	// or one naming no perk, falls back on the item's kind. a_extra can be
	// null, and then the base form says what kind of weapon this is.
	[[nodiscard]] Standing Of(const RE::TESBoundObject& a_object, const RE::ExtraDataList* a_extra,
		std::span<const Materials::Line> a_bill);

	// Where the player stands on the perk a recipe names in its condition. None
	// for a recipe naming no perk that prices a repair, a perk with a line on
	// its perk page. Where it names 2, which many weapon mods do, the one the
	// player has taken furthest by the share of its ranks counts.
	[[nodiscard]] Standing OfRecipe(const RE::BGSConstructibleObject& a_recipe);

	// Where the player stands on Scrapper, whose ranks raise what a spare
	// restores. No perk when Fallout4.esm has none.
	[[nodiscard]] Standing Scrapper();

	// What repairing a broken item costs the player at this rank, between the 2
	// multiples. No perk at all costs the full multiple.
	[[nodiscard]] float Multiple(const Standing& a_standing);

	// What a_rank of a_ranks takes off a repair, in whole percent, for its
	// description: an equal share of iPerkComponentDiscount a rank, rounded
	// half up. At 50, 13 25 38 50 on a 4 rank perk and 17 33 50 on a 3 rank
	// one. 0 with no ranks.
	[[nodiscard]] std::uint32_t Discount(std::uint32_t a_rank, std::uint32_t a_ranks);
}
