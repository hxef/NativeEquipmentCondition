#pragma once

#include "Condition/Materials/Loose.h"
#include "UI/Repair/Workbench/Spares.h"

#include "hxef/Plugin.h"

#include <cstdint>
#include <span>
#include <string>
#include <vector>

// What a spare repair does with the spare's mods, iKeepSpareMods. Private to
// this folder.
//
// The spare's frame, its own scrap recipe, is always used up, and so is
// every mod no workbench takes off. Each other mod is either used up or
// comes back as the loose mod a mod swap returns, see Materials/Loose.h. A
// plan names the mods that come back, and the spare worked for it, see
// SpareOn, pays for the repair with the rest. Off keeps nothing, so the spare
// repairs and salvages exactly as when it is used up whole. Cheapest and
// Priciest work each plan alone. The 2 boxes that pick the mods are in
// SpareModBox.h, and a plan picked there restores by the mods' shares, see
// SpareShares.h.
namespace Workbench
{
	// The settings of iKeepSpareMods, by their number.
	enum class KeepMods : std::int32_t
	{
		kOff = 0,
		// Use up the mods the repair needs, the cheapest first.
		kCheapest = 1,
		// The same, the priciest first.
		kPriciest = 2,
		// A box picks the mods to use up.
		kChooseUse = 3,
		// A box picks the mods to keep.
		kChooseKeep = 4
	};

	// iKeepSpareMods as it stands. Any other number reads as 3, Choose mods
	// to use up, the default.
	[[nodiscard]] KeepMods KeepModsNow();

	// Reads into a_spare the mods of a_extra that come off, in the order the
	// bench lists mods: by value, the cheapest first, then by name and form
	// ID. Then those of a_kept, 1 mod for each form ID. Returns their form
	// IDs, the plan as Materials::Yield takes it.
	std::vector<std::uint32_t> ReadMods(Spare& a_spare, const RE::ExtraDataList* a_extra, std::span<const std::uint32_t> a_kept);

	// Fills a_spare's landing, mended and shown for a_item from its worth and
	// gain, the spare worked alone, see those fields in Spares.h. At CND
	// decimals Off the whole part of shown is the steps the worth pays before
	// LEAST_GAIN, so the box never claims more than the worth pays.
	void Land(Spare& a_spare, const Selection& a_item, const Priced& a_priced);

	// Whether a repair that lands on a_tenths mends the rest for free: from
	// FreeFromTenths up, short of full.
	[[nodiscard]] bool Mends(std::uint32_t a_tenths);

	// What a_worth, paying a_gain whole steps, restores to a_item in tenths,
	// as the box of spares writes it: the landing less the card's number now,
	// +10.4% from 60.4% to 70.8%. At CND decimals Off 10 times a_gain, which
	// leaves a free mend out.
	[[nodiscard]] std::uint32_t RestoredTenths(const Selection& a_item, const Priced& a_priced, std::uint32_t a_worth, std::uint32_t a_gain);

	// The plan of Cheapest and Priciest used up first for a_whole, the spare
	// worked with nothing kept: the frame first, then 1 mod at a time, the
	// cheapest or the priciest first, until a_item reaches the condition its
	// card reads after a_whole, a tenth at CND decimals Fractions only and
	// Always. A mod that adds no worth is passed over, so it comes back.
	// Every mod not used up is kept. Nothing for the other settings.
	// Says it in the trace.
	[[nodiscard]] std::vector<std::uint32_t> AutoKept(const Selection& a_item, const Priced& a_priced, const Spare& a_whole,
		KeepMods a_setting);

	// The trace's lines for a pick: which mods of a_whole can come off, and
	// the loose mods a_used handed back, nothing for none.
	void TraceSplit(const Spare& a_whole);
	void TraceHandedBack(const Spare& a_used);

	// "Kept Long Ported Barrel, Suppressor and Standard Sights.", the corner
	// line for the mods a spare handed back, the priciest first, or empty for
	// none.
	[[nodiscard]] std::string KeptLine(std::span<const Materials::LooseMod> a_kept);
}
