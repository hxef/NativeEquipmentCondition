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
// they restore worked alone. What the mods add between those 2 is shared out
// among them in tenths by what each scraps into before any rounding, see
// Materials::Weights, so the shares add up to exactly that. A plan restores
// the kept-all number plus the shares of the mods it uses up: a Combat Rifle
// at 60% with a spare at 80% and Scrapper 1 shows 60.5%, and Standard
// Magazine +5.3% and Recoil Compensating Stock +16.9% land on 82.7%. A mod
// that scraps into nothing gets 0, so keeping it costs nothing. When the
// whole spare pays for more than the item misses, more is handed out in the
// same proportion, so the mods the item needs fill it and the rest come
// back. So while the whole spare restores at least as much as the kept-all
// spare and does not fill the item, a row keeps its number after a pick and
// a box's rows add up to USE UP THE REST. Cheapest and Priciest work each
// plan alone, see AutoKept. Nothing is kept between calls, so a rank or a
// setting that changes counts at the next box.
namespace Workbench
{
	// 605 tenths as 60.5, for the trace.
	[[nodiscard]] inline double AsPercent(std::int64_t a_tenths)
	{
		return static_cast<double>(a_tenths) / 10.0;
	}

	// Where a plan brings the item.
	struct Landing
	{
		// The box's number, before a free mend and as the box writes it.
		std::int32_t  before{ 0 };
		std::int32_t  shown{ 0 };
		// What the repair writes, whether that is a free mend, and the whole
		// steps the repair pays for.
		std::uint32_t landing{ 0 };
		bool          mended{ false };
		std::uint32_t steps{ 0 };
	};

	// The 2 ends of 1 spare for 1 item, and the mods' shares.
	struct Shares
	{
		// The item's card number, in tenths.
		std::uint32_t from{ 0 };
		// The spare with every mod kept and the whole spare, as each lands
		// worked alone.
		Landing keptAll;
		Landing whole;
		// Every mod that comes off by form ID, in the box's order, and its
		// share in tenths.
		std::vector<std::uint32_t> mods;
		std::vector<std::uint32_t> shares;
	};

	// The shares of a_whole, the spare worked with nothing kept, on a_item.
	// Says them in the trace. Nothing once the spare is gone.
	[[nodiscard]] std::optional<Shares> SharesOf(const Selection& a_item, const Priced& a_priced, const Spare& a_whole);

	// Where the plan a_kept brings the item: an end as it lands alone, else
	// the kept-all number plus the shares of the mods it uses up. Each form
	// ID of a_kept keeps the first mod of that ID not kept yet, as ReadMods
	// does. The steps are those of the landing before a free mend, never
	// fewer than the cheaper end pays nor more than the end that costs more.
	[[nodiscard]] Landing LandingOf(const Shares& a_shares, std::span<const std::uint32_t> a_kept);

	// a_whole worked for the plan a_kept, its own scrap and what it keeps.
	// Its gain, landing and mended come from LandingOf, while shown,
	// restores, unranked and unpriced stay those of its own worth. Nothing
	// once the spare is gone.
	[[nodiscard]] std::optional<Spare> PlanOn(const Selection& a_item, const Priced& a_priced, const Spare& a_whole,
		std::span<const std::uint32_t> a_kept);
}
