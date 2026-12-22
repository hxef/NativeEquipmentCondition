#pragma once

#include "Condition/Materials/Loose.h"
#include "Condition/Materials/Materials.h"

#include <cstdint>
#include <span>
#include <vector>

// What a worn copy scraps into. The game counts each component of a scrap
// from the count its recipes add up to, see Gameplay/Scrapping. NEC scales
// that count by the copy's condition first, and the game then halves it,
// applies its perks and Scrapper and rounds down as it always does. A count
// of 0 gives nothing, but a worn copy whose every count comes to 0 still
// gives 1 component, see LeastPart. Weights is the same count without that
// rounding, by which a spare's mods share what they restore together.
namespace Materials
{
	// 1 form a copy's recipes name: the count they add up to, before any
	// scaling, and what ScrapRewardCount gave for it.
	struct Tallied
	{
		const RE::TESForm* form{ nullptr };
		std::uint32_t      count{ 0 };
		std::uint32_t      given{ 0 };
	};

	// The 1 component a worn copy scraps into when every form of a_tally
	// gave 0, so a scrap never comes to nothing: the one with the biggest
	// count, a scrap item's count added to its component's, the lowest form
	// ID among equals. A 0% Hunting Rifle gives 1 Steel and a 0% leather
	// piece 1 Leather. Nothing when a form gave any, or when none is a
	// component with a scrap item. The bench, workshop mode and Yield all
	// ask it.
	[[nodiscard]] const RE::BGSComponent* LeastPart(std::span<const Tallied> a_tally);

	// a_count scaled by a_percent, the copy's whole percent of condition from
	// 0 to 100, with a half rounding up: 11 Steel at 30% is 3, 2 Leather at
	// 75% is 2 and at 74% is 1. At 100 it is a_count, so new gear scraps as
	// vanilla.
	[[nodiscard]] std::uint32_t ScrapIn(std::uint32_t a_count, std::uint32_t a_percent);

	// The share of a count scrapping gives, fBuildableScrapCountMultBase in
	// vanilla, in tenths. A spare's count goes in divided by it, so vanilla's
	// count gives the whole count back.
	inline constexpr std::uint32_t SCRAPPED_TENTHS = 5;

	// What a_object with a_extra at a_percent is worth as a spare, component by
	// component: its scrap as the bench works it out, without the halving. The
	// bench's walk is the recipe of every enabled mod, the legendary one too,
	// and the item's own scrap recipe, with nothing borrowed. Each form those
	// recipes name is counted apart, scaled by ScrapIn and then doubled, and
	// vanilla's own count takes it from there, so a Hunting Rifle's 2 Steel
	// scrap items and the Steel its mods ask for are 2 counts. A component the
	// game counts at 0 is left out, so without Scrapper a spare holds only the
	// common ones, and a worn spare left with none holds the 1 component of
	// LeastPart. a_tenths scales the doubled count before vanilla's count, in
	// tenths and rounded down, 10 for none and SCRAPPED_TENTHS for exactly
	// what scrapping gives. With a_scrapper false the components only a
	// Scrapper rank gives count as 0, as for a player with no rank. a_kept
	// names mods by form ID that come back whole as loose mods, see Loose.h:
	// each passes over 1 enabled entry of the mod list, so its recipe counts
	// for nothing. With none kept every mod counts. a_extra can be null.
	[[nodiscard]] std::vector<Part> Yield(const RE::TESBoundObject& a_object, const RE::ExtraDataList* a_extra,
		std::uint32_t a_percent, std::uint32_t a_tenths, bool a_scrapper = true, std::span<const std::uint32_t> a_kept = {});

	// How many times a recipe's count Weights asks vanilla's count for, so the
	// answer keeps 3 decimals of a component.
	inline constexpr std::uint32_t WEIGHT_SCALE = 1000;

	// What each of a_mods scraps into by its own recipe before any rounding,
	// in worth, 1 number per mod: each line through vanilla's count at
	// WEIGHT_SCALE times its count, Scrapper included, times the component's
	// value, and no condition. A Standard Magazine of 5 Steel, 3 Screws, 3
	// Springs and 4 Adhesive weighs 27750 at Scrapper 1, while a finished
	// item, a component of no value and a mod no recipe builds weigh 0. With
	// a_only, each mod's count of that component alone, as LeastPart counts.
	[[nodiscard]] std::vector<std::uint64_t> Weights(std::span<const LooseMod> a_mods, const RE::BGSComponent* a_only = nullptr);
}
