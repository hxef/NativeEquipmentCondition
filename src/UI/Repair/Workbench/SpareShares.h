#pragma once

#include "UI/Repair/Workbench/Bench.h"
#include "UI/Repair/Workbench/Cost.h"
#include "UI/Repair/Workbench/Spares.h"

#include "hxef/Plugin.h"

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

// What a spare's mods restore together, shared out among them for a plan the
// player picks in the 2 boxes of Keep spare mods. Private to this folder.
//
// The spare with every mod kept and the spare used up whole restore what
// they restore worked alone, but the whole one 0.1% for each listed mod over
// the kept-all one at least. What the mods add between those 2 is shared out
// among them in tenths by what each scraps into before any rounding, see
// Materials::Weights, so the shares add up to exactly that. Each gets 0.1% at
// least, also a mod that scraps into nothing, so every mod used up restores
// something. A plan restores the kept-all number plus the shares of the mods
// it uses up: a Combat Rifle at 60% with a spare at 80% and Scrapper 1 shows
// 62%, and Standard Magazine +5.1% and Recoil Compensating Stock +16.2% land
// on 83.3%.
//
// When the whole spare pays for more than the item misses, more is handed
// out in the same proportion, so the mods the item needs fill it and the
// rest come back. While it does not fill the item, a row keeps its number
// after a pick and a box's rows add up to USE UP THE REST. The 1 exception is
// a mod listed twice, whose 2 rows both read the later one's share. Cheapest
// and Priciest work each plan alone, see AutoKept, so 0.1% never lifts them.
// Nothing is kept between calls, so a rank or a setting that changes counts
// at the next box.
namespace Workbench
{
	// 605 tenths as 60.5, for the trace.
	[[nodiscard]] inline double AsPercent(std::uint64_t a_tenths)
	{
		return static_cast<double>(a_tenths) / 10.0;
	}

	// Where a plan brings the item.
	struct Landing
	{
		// What the box shows and the repair writes, in tenths, whether that is
		// a free mend, and the whole steps the repair pays for.
		std::uint32_t landing{ 0 };
		bool          mended{ false };
		std::uint32_t steps{ 0 };
	};

	// The 2 ends of 1 spare's list for 1 item, and the mods' shares, all in
	// tenths but the steps.
	struct Shares
	{
		// The item's condition.
		std::uint32_t from{ 0 };
		// Where the spare brings it with every mod kept and used up whole,
		// before a free mend.
		std::uint32_t keptAll{ 0 };
		std::uint32_t whole{ 0 };
		// The whole steps the 2 ends pay for worked alone, the fewer and the
		// more.
		std::uint32_t fewest{ 0 };
		std::uint32_t most{ 0 };
		// Every mod that comes off by form ID, in the box's order, and its
		// share.
		std::vector<std::uint32_t> mods;
		std::vector<std::uint32_t> shares;
	};

	// The shares of a_whole, the spare worked with nothing kept, on a_item.
	// Says them in the trace. Nothing once the spare is gone.
	[[nodiscard]] std::optional<Shares> SharesOf(const Selection& a_item, const Priced& a_priced, const Spare& a_whole);

	// Where the plan a_kept brings the item: the kept-all number plus the
	// shares of the mods it uses up, the whole spare's at most. Each form ID
	// of a_kept keeps the first mod of that ID not kept yet, as ReadMods does.
	// The steps are those of the landing before a free mend, never fewer than
	// the cheaper end pays nor more than the end that costs more.
	[[nodiscard]] Landing LandingOf(const Shares& a_shares, std::span<const std::uint32_t> a_kept);

	// a_whole worked for the plan a_kept, its own scrap and what it keeps.
	// Its gain, landing and mended come from LandingOf, while unmended stays
	// that of its own worth. Nothing once the spare is gone.
	[[nodiscard]] std::optional<Spare> PlanOn(const Selection& a_item, const Priced& a_priced, const Spare& a_whole,
		std::span<const std::uint32_t> a_kept);

	// Fills restores, unranked and unpriced of a_spare, worked with nothing
	// kept, for the box of spares: where it brings a_item, a free mend
	// included, less the condition now. While iKeepSpareMods opens the list of
	// its mods, that is where USE UP THE REST lands there, so the 2 boxes
	// agree, and the 2 numbers without a rank are the same list worked without
	// it. In the other modes and with no mod listed it is the spare's own. The
	// caller keeps a_spare.extra alive, see ScrapWorth.
	void CountRestored(Spare& a_spare, const Selection& a_item, const Priced& a_priced);
}
