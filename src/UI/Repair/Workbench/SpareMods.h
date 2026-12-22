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
// SpareModBox.h, and a plan picked there restores by the mods' shares, 0.1%
// for each mod it uses up at least, see SpareShares.h.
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

	// The tenth a_worth brings a_item to by itself, before a free mend: the
	// tenth it reaches on the curve in Repair.h, 99.9% at most short of full,
	// but LeastTenths above the condition now at least.
	[[nodiscard]] std::uint32_t Unmended(const Selection& a_item, const Priced& a_priced, std::uint32_t a_worth);

	// Fills a_spare's landing, mended and unmended for a_item from its worth,
	// the spare worked alone, see those fields in Spares.h.
	void Land(Spare& a_spare, const Selection& a_item, const Priced& a_priced);

	// Whether a repair that lands on a_tenths mends the rest for free: from
	// FreeFromTenths up, short of full.
	[[nodiscard]] bool Mends(std::uint32_t a_tenths);

	// The plan of Cheapest and Priciest used up first for a_whole, the spare
	// worked with nothing kept: the frame first, then 1 mod at a time, the
	// cheapest or the priciest first, until a_item reaches the condition
	// a_whole brings it to, to the tenth. A mod that adds no worth is passed
	// over, so it comes back.
	// Every mod not used up is kept. Nothing for the other settings.
	// Says it in the trace.
	[[nodiscard]] std::vector<std::uint32_t> AutoKept(const Selection& a_item, const Priced& a_priced, const Spare& a_whole,
		KeepMods a_setting);

	// The trace's lines for a pick: which mods of a_whole can come off, and
	// the loose mods a_used handed back, nothing for none.
	void TraceSplit(const Spare& a_whole);
	void TraceHandedBack(const Spare& a_used);

	// a_mods with the priciest first, then by name and form ID, the order
	// every text that names the mods handed back lists them in.
	[[nodiscard]] std::vector<const Materials::LooseMod*> PriciestFirst(std::span<const Materials::LooseMod> a_mods);

	// "Kept Long Ported Barrel, Suppressor and Standard Sights.", the corner
	// line for the mods a spare handed back, the priciest first, or empty for
	// none.
	[[nodiscard]] std::string KeptLine(std::span<const Materials::LooseMod> a_kept);
}
