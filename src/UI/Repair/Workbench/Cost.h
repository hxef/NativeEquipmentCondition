#pragma once

#include "Core/Plugin.h"

#include "Condition/CraftingPerks/CraftingPerks.h"
#include "Condition/Materials/Materials.h"
#include "UI/Repair/Workbench/Bench.h"

#include <cstdint>
#include <string>
#include <vector>

// What a repair costs at the workbench. Private to this folder.
//
// A gun or a piece of armor is a bill of components, its own and its mods', and
// repairing it from 0 costs 2 times that bill with no rank of its perk, falling
// to 1 at the perk's top rank, see CraftingPerks.h. From any condition above 0
// it costs less, along the curve in Repair.h. What is owed is a whole number of
// units from the bill, rounded once on the whole bill: rounding each component
// on its own would take a whole last 10 away on a gun built from many small
// amounts. Every paid repair also takes supplies, see Supplies.h, and BillOf
// puts the 2 together, a supply the components already take counted toward
// them while bSuppliesCountAsComponents is on.
namespace Workbench
{
	// What repairing an item from 0 costs, as a multiple of everything it is
	// built from, before the player's perk is counted.
	inline constexpr float WRECK_MULTIPLE = CraftingPerks::UNSKILLED_MULTIPLE;

	// A multiple with fBenchCostMult on it, see Settings.h. Every multiple the
	// bench prices with passes through here, so the setting halves or doubles
	// every bill and each perk rank still takes off its share.
	[[nodiscard]] float Scaled(float a_multiple);

	// The multiple an item is priced at under a_standing, with fBenchCostMult
	// on it.
	[[nodiscard]] float MultipleOf(const CraftingPerks::Standing& a_standing);

	// What an item is built from and which perk prices it, read once for every
	// level on offer. The order is the bill laid out one unit at a time, one
	// unit longer than the most the item could owe, so a repair is never free
	// while fBenchCostMult is above 0.
	// units is 0 for an item nothing prices, such as one in a load order with
	// no scrap recipe of its kind to borrow, see Materials.h: the bench has
	// nothing to rebuild it from and refuses, and a trader repairs it by worth.
	struct Priced
	{
		std::vector<Materials::Part>         built;
		std::vector<const RE::BGSComponent*> order;
		std::uint32_t                        units{ 0 };
		CraftingPerks::Standing              standing;
		float                                multiple{ WRECK_MULTIPLE };
	};

	// Reads the scrap lists as they stand, then prices the item. Run once per
	// repair, at the REPAIR press, and the rest of the repair takes its
	// result.
	[[nodiscard]] Priced PriceOf(const Selection& a_selection);

	// The same on the scrap lists as last read, for a thread where a script
	// may change a list meanwhile, see Materials::ReadScrapLists.
	[[nodiscard]] Priced PriceAsLastRead(const Selection& a_selection);

	// The components one repair takes, from one condition to another, both in
	// tenths of the card's number: the part of the order between what is owed
	// at each end, so a repair in steps adds up to one in one go. Never empty
	// while fBenchCostMult is above 0: where both ends owe the same count the
	// next unit is charged. Empty at 0, where the bench mends instead, see
	// FreeRepairs in Bench.h.
	[[nodiscard]] std::vector<Materials::Part> CostOf(const Priced& a_priced, std::uint32_t a_from, std::uint32_t a_to);

	// What one repair takes from the player to bring a_selection from the
	// number its card shows to a_to, a whole percent, the bill every box
	// lists: the supplies of the item, see Supplies.h, joined by
	// Supplies::Add to CostOf for the part of the way below
	// Supplies::FromTenths(). With the supplies at 0 it is CostOf itself. A
	// 10mm Pistol from 90% to 100% takes 1 Oil and 1 Cloth, and from 40.4% to
	// 100% those and CostOf from 40.4% to 88%, the first whole percent from
	// 87.5. Where the load order has none of the supplies, it falls back to
	// CostOf, so a paid repair is never free.
	[[nodiscard]] std::vector<Materials::Part> BillOf(const Priced& a_priced, const Selection& a_selection, std::uint32_t a_to);

	// The condition levels above the one the item already has.
	[[nodiscard]] std::vector<std::uint32_t> Above(const Selection& a_selection);

	// The levels worth offering: the ones above the current condition, minus
	// any costing exactly what the next level up costs, by BillOf. A board is
	// 2 wood in all, so every level from 60 up costs the same 1 unit. Every
	// level from Supplies::FromTenths() up costs the same too, since the
	// components stop there and only the supplies go on.
	[[nodiscard]] std::vector<std::uint32_t> Offered(const Selection& a_selection, const Priced& a_priced);

	// What the trace file calls a bill of components.
	[[nodiscard]] std::string Spell(const std::vector<Materials::Part>& a_parts);

	// How many component units count for each perk, for the trace: one entry
	// per perk, most first. Parts whose recipe needs no perk are listed under
	// nobody.
	[[nodiscard]] std::string Vote(const Selection& a_selection);
}
