#include "Gameplay/Scrapping/Scrapping.h"

#include "Condition/Condition.h"
#include "Condition/Repair.h"

#include "hxef/Patch/Patch.h"

#include <cstddef>

namespace Scrapping
{
	namespace
	{
		// The 2 calls of Workshop::BuildScrapRewards that make a scrap list:
		// RequestScrap's for the $SCRAP box, and ScrapReference's when it is
		// handed no list, for what is linked to a scrapped object and for the
		// console's cell sweep. The box's yes hands its own list on, so it
		// never builds a 2nd one.
		constexpr hxef::Patch::CallSite BOX_SITE{ hxef::Patch::AE{ 2195194, 0xDB }, hxef::Patch::OG{ 1402505, 0x61 }, "workshop scrap box" };
		constexpr hxef::Patch::CallSite NO_BOX_SITE{ hxef::Patch::AE{ 2195125, 0x386 }, hxef::Patch::OG{ 636327, 0x2CB }, "workshop scrap no box" };

		// The tail jump of Workshop::ScrapRewardCount into ScrapRewardCount,
		// once per component of a list. The workshop's info card runs it too,
		// with no list built, and stays vanilla.
		constexpr hxef::Patch::CallSite COUNT_SITE{ hxef::Patch::AE{ 2194969, 0xC5, true }, hxef::Patch::OG{ 1531126, 0xC5, true }, "workshop scrap count" };

		using ListLink = hxef::Patch::Link<decltype(&RE::Workshop::BuildScrapRewards)>;

		// The count only scales the list the list calls noted an item for,
		// so the 3 go in together.
		hxef::Patch::Held g_lists;
		ListLink        g_listLinks[2];
		CountLink       g_countLink;

		// The item a list is being built for. A list is built on 1 thread,
		// from the list call to its counts, so a thread local carries it.
		// Empty for an item that scraps as vanilla.
		struct Noted
		{
			const RE::TESBoundObject* item{ nullptr };
			std::uint32_t             percent{ 0 };
		};

		thread_local Noted t_noted{};

		Noted NoteOf(RE::TESObjectREFR* a_ref)
		{
			const auto* item = a_ref ? a_ref->GetObjectReference() : nullptr;
			const auto  percent = item ? Condition::Percent(*item, a_ref->extraList.get()) : std::nullopt;
			if (!percent || *percent >= Repair::FULL) {
				return {};
			}
			return Noted{ item, static_cast<std::uint32_t>(*percent) };
		}

		// How many items a_ref stands for, read as BuildScrapRewards reads it
		// to multiply each count: a dropped pile is 1 reference with a count,
		// anything else counts 1.
		std::uint32_t ItemsOf(const RE::TESObjectREFR* a_ref)
		{
			const auto count = a_ref && a_ref->extraList ? a_ref->extraList->GetCount() : std::int16_t{ 1 };
			return count > 0 ? static_cast<std::uint32_t>(count) : 0U;
		}

		template <std::size_t I>
		void ListHk(RE::TESObjectREFR* a_ref, bool a_ownRecipeOnly, RE::BSScrapArray<RE::BSTTuple<RE::TESBoundObject*, std::uint32_t>>** a_rewards)
		{
			// Scrapping 1 object can scrap what is linked to it, a list built
			// inside another, so the outer item is put back after.
			const auto outer = t_noted;
			const auto items = ItemsOf(a_ref);
			Tally      tally;
			t_noted = g_lists.Runs(g_listLinks[I]) ? NoteOf(a_ref) : Noted{};
			g_listLinks[I](a_ref, a_ownRecipeOnly, a_rewards);
			t_noted = outer;

			// 1 component for each item of a dropped pile, as a pile of 3
			// scraps into what 3 scrapped one by one give.
			auto* part = items ? tally.LeastPart("workshop", items) : nullptr;
			if (part && a_rewards && *a_rewards) {
				(*a_rewards)->emplace_back(part, items);
			}
		}

		std::uint32_t CountHk(RE::TESForm* a_form, std::uint32_t a_count, bool a_applyBase, bool a_skipScalar)
		{
			const auto noted = t_noted;
			if (!g_lists.Runs(g_countLink) || !noted.item) {
				return g_countLink(a_form, a_count, a_applyBase, a_skipScalar);
			}
			return Count(g_countLink, "workshop", *noted.item, noted.percent, a_form, a_count, a_applyBase, a_skipScalar);
		}
	}

	void InstallWorkshop()
	{
		g_lists = hxef::Patch::PatchTogether({
			{ BOX_SITE, RE::ID::Workshop::BuildScrapRewards, reinterpret_cast<std::uintptr_t>(&ListHk<0>), &g_listLinks[0] },
			{ NO_BOX_SITE, RE::ID::Workshop::BuildScrapRewards, reinterpret_cast<std::uintptr_t>(&ListHk<1>), &g_listLinks[1] },
			{ COUNT_SITE, RE::ID::ScrapRewardCount, reinterpret_cast<std::uintptr_t>(&CountHk), &g_countLink },
		});

		if (g_lists) {
			REX::INFO("Worn weapons and armor scrap into fewer components in workshop mode.");
		} else {
			REX::WARN("Worn weapons and armor will scrap into as many components as new ones in workshop mode.");
		}
	}
}
