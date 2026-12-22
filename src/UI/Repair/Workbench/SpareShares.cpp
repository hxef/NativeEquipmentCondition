#include "UI/Repair/Workbench/SpareShares.h"

#include "Condition/Condition.h"
#include "Condition/CraftingPerks/CraftingPerks.h"
#include "Condition/Materials/Yield.h"
#include "Condition/Repair.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "UI/Repair/Workbench/SpareMods.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <numeric>
#include <string>
#include <tuple>
#include <utility>

namespace Workbench
{
	namespace
	{
		using Condition::FULL_TENTHS;
		using Condition::TENTHS_PER_PERCENT;

		// The least a listed mod restores when it is used up: 0.1%.
		constexpr std::uint32_t LEAST_SHARE = 1;

		// a_total shared out by a_weights, each share rounded down, then 1
		// more to the biggest remainders until the shares add up to a_total,
		// a tie to the earlier weight. 7 by 1, 1 and 1 gives 3, 2 and 2. A
		// weight of 0 gets 0, and all of 0 give nothing.
		[[nodiscard]] std::vector<std::uint64_t> ShareOut(std::uint64_t a_total, std::span<const std::uint64_t> a_weights)
		{
			std::vector<std::uint64_t> out(a_weights.size(), 0);
			const auto                 sum = std::accumulate(a_weights.begin(), a_weights.end(), std::uint64_t{ 0 });
			if (a_total == 0 || sum == 0) {
				return out;
			}
			std::vector<std::size_t> order(a_weights.size());
			std::uint64_t            given = 0;
			for (std::size_t i = 0; i < a_weights.size(); i++) {
				out[i] = a_total * a_weights[i] / sum;
				given += out[i];
				order[i] = i;
			}
			std::ranges::stable_sort(order, [&](std::size_t a_left, std::size_t a_right) {
				return a_total * a_weights[a_left] % sum > a_total * a_weights[a_right] % sum;
			});
			for (std::size_t i = 0; given < a_total && i < order.size(); i++, given++) {
				out[order[i]]++;
			}
			return out;
		}

		// ShareOut with LEAST_SHARE for every weight: one whose share comes to
		// 0 gets it, and the others share the rest by their weights again. 7
		// by 5, 1 and 0 gives 5, 1 and 1. a_total is LEAST_SHARE for each
		// weight at least.
		[[nodiscard]] std::vector<std::uint64_t> ShareOutToAll(std::uint64_t a_total, std::span<const std::uint64_t> a_weights)
		{
			std::vector<std::uint64_t> weights{ a_weights.begin(), a_weights.end() };
			std::vector<bool>          least(weights.size(), false);
			for (;;) {
				const auto lifted = static_cast<std::uint64_t>(std::ranges::count(least, true));
				// The mods left can all weigh 0. Then they share alike.
				if (std::ranges::all_of(weights, [](std::uint64_t a_weight) { return a_weight == 0; })) {
					for (std::size_t i = 0; i < weights.size(); i++) {
						weights[i] = least[i] ? 0 : 1;
					}
				}
				auto out = ShareOut(a_total - lifted * LEAST_SHARE, weights);
				bool again = false;
				for (std::size_t i = 0; i < out.size(); i++) {
					if (!least[i] && out[i] == 0) {
						least[i] = true;
						weights[i] = 0;
						again = true;
					}
				}
				if (again) {
					continue;
				}
				for (std::size_t i = 0; i < out.size(); i++) {
					if (least[i]) {
						out[i] = LEAST_SHARE;
					}
				}
				return out;
			}
		}

		// Where a list's USE UP THE REST lands, before a free mend: where the
		// whole spare does by itself, but LEAST_SHARE for each of a_mods mods
		// over a_keptAll at least, so each has its share to give. Never past
		// full.
		[[nodiscard]] std::uint32_t WholeEnd(std::uint32_t a_alone, std::uint32_t a_keptAll, std::size_t a_mods)
		{
			return std::min(std::max(a_alone, a_keptAll + static_cast<std::uint32_t>(a_mods) * LEAST_SHARE), FULL_TENTHS);
		}

		// The form IDs of every mod of a_spare that comes off, the plan that
		// keeps them all.
		[[nodiscard]] std::vector<std::uint32_t> EveryMod(const Spare& a_spare)
		{
			std::vector<std::uint32_t> out;
			for (const auto& mod : a_spare.mods) {
				out.push_back(mod.FormID());
			}
			return out;
		}
	}

	// -----------------------------------------------------------------------
	// The shares
	// -----------------------------------------------------------------------

	std::optional<Shares> SharesOf(const Selection& a_item, const Priced& a_priced, const Spare& a_whole)
	{
		auto       every = EveryMod(a_whole);
		const auto keptAll = SpareOn(a_item, a_priced, a_whole.extra, every);
		if (!keptAll) {
			return std::nullopt;
		}

		Shares out;
		out.from = std::min(a_item.tenths, FULL_TENTHS);
		out.keptAll = keptAll->unmended;
		out.whole = WholeEnd(a_whole.unmended, keptAll->unmended, every.size());
		std::tie(out.fewest, out.most) = std::minmax(keptAll->gain, a_whole.gain);
		out.mods = std::move(every);

		// What the mods add together, 0 only when the kept-all spare fills the
		// item. When the whole spare pays for more than the item misses, the
		// part of the mods' worth the item needs fills it. Where the room to
		// full is under LEAST_SHARE for each mod, that much is handed out
		// still, and the first mods picked fill the item.
		const std::uint64_t added = out.whole - out.keptAll;
		auto                total = added;
		if (added > 0) {
			const auto full = PriceOfSteps(a_priced, out.from, Repair::PercentFrom(FULL_TENTHS - out.from));
			if (a_whole.worth > keptAll->worth && a_whole.worth > full) {
				const auto need = std::max(full - keptAll->worth, 1.0);
				total = std::max(added, static_cast<std::uint64_t>(std::ceil(static_cast<double>(added * (a_whole.worth - keptAll->worth)) / need)));
			}
			total = std::max(total, std::uint64_t{ out.mods.size() } * LEAST_SHARE);
		}

		auto weights = Materials::Weights(a_whole.mods);
		// When no mod's recipe gives anything, the worn copy's 1 component
		// alone makes what the mods add, so each weighs its count of it.
		const RE::BGSComponent* only = nullptr;
		if (total > 0 && std::ranges::all_of(weights, [](std::uint64_t a_weight) { return a_weight == 0; }) && a_whole.scrap.size() == 1 &&
			a_whole.scrap.front().count == 1) {
			only = a_whole.scrap.front().component;
			weights = Materials::Weights(a_whole.mods, only);
		}
		out.shares.assign(weights.size(), 0);
		if (total > 0) {
			std::ranges::transform(ShareOutToAll(total, weights), out.shares.begin(), [](std::uint64_t a_share) { return static_cast<std::uint32_t>(a_share); });
		}

		if (Trace::IsOpen()) {
			std::string listed;
			for (std::size_t i = 0; i < a_whole.mods.size(); i++) {
				listed += std::format("{:s}{:s} {:.1f} (weight {:d})", i == 0 ? ": " : ", ", a_whole.mods[i].name, AsPercent(out.shares[i]), weights[i]);
			}
			Trace::Line("menu", "Workbench shares {:.1f}% among {:d} mods of {:s}, handing out {:.1f}%, from {:.1f}% to {:.1f}%{:s}{:s}",
				AsPercent(added), a_whole.mods.size(), a_whole.name, AsPercent(total),
				AsPercent(out.keptAll), AsPercent(out.whole), listed,
				only ? std::format(", by their count of {:s}", RE::TESFullName::GetFullName(*only)) : std::string{});
		}
		return out;
	}

	// -----------------------------------------------------------------------
	// Where a plan brings the item
	// -----------------------------------------------------------------------

	Landing LandingOf(const Shares& a_shares, std::span<const std::uint32_t> a_kept)
	{
		std::vector<bool> kept(a_shares.mods.size(), false);
		for (const auto id : a_kept) {
			for (std::size_t i = 0; i < kept.size(); i++) {
				if (!kept[i] && a_shares.mods[i] == id) {
					kept[i] = true;
					break;
				}
			}
		}
		// With none kept the shares add up to the whole end or more, which
		// the cap brings back to it.
		auto reached = a_shares.keptAll;
		for (std::size_t i = 0; i < kept.size(); i++) {
			reached += kept[i] ? 0 : a_shares.shares[i];
		}
		reached = std::min(reached, a_shares.whole);

		Landing out;
		// A plan that fills the item pays the steps to full, rounded up as
		// GainOf counts them, 5 from 95.5%.
		const auto steps = reached >= FULL_TENTHS ? Repair::PercentFrom(FULL_TENTHS - a_shares.from) : (reached - a_shares.from) / TENTHS_PER_PERCENT;
		out.steps = std::clamp(steps, a_shares.fewest, a_shares.most);
		out.mended = Mends(reached);
		out.landing = out.mended ? FULL_TENTHS : reached;
		return out;
	}

	std::optional<Spare> PlanOn(const Selection& a_item, const Priced& a_priced, const Spare& a_whole, std::span<const std::uint32_t> a_kept)
	{
		const auto shares = SharesOf(a_item, a_priced, a_whole);
		auto       plan = shares ? SpareOn(a_item, a_priced, a_whole.extra, a_kept) : std::nullopt;
		if (!plan) {
			return std::nullopt;
		}
		const auto landing = LandingOf(*shares, a_kept);
		plan->gain = landing.steps;
		plan->landing = landing.landing;
		plan->mended = landing.mended;
		return plan;
	}

	void CountRestored(Spare& a_spare, const Selection& a_item, const Priced& a_priced)
	{
		const auto mods = Settings::KeepSpareModsAsks(std::to_underlying(KeepModsNow())) ? EveryMod(a_spare) : std::vector<std::uint32_t>{};
		const auto restored = [&](const Priced& a_at, bool a_scrapper) {
			auto reached = Unmended(a_item, a_at, ScrapWorth(a_item, a_spare, a_scrapper, {}));
			if (!mods.empty()) {
				reached = WholeEnd(reached, Unmended(a_item, a_at, ScrapWorth(a_item, a_spare, a_scrapper, mods)), mods.size());
			}
			return (Mends(reached) ? FULL_TENTHS : reached) - std::min(a_item.tenths, FULL_TENTHS);
		};
		a_spare.restores = restored(a_priced, true);
		a_spare.unranked = CraftingPerks::Scrapper().rank > 0 ? restored(a_priced, false) : a_spare.restores;
		a_spare.unpriced = a_spare.restores;
		if (a_priced.standing.rank > 0) {
			auto unskilled = a_priced;
			unskilled.standing.rank = 0;
			unskilled.multiple = MultipleOf(unskilled.standing);
			a_spare.unpriced = restored(unskilled, true);
		}
	}
}
