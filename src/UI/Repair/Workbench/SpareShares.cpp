#include "UI/Repair/Workbench/SpareShares.h"

#include "Condition/Condition.h"
#include "Condition/Materials/Yield.h"
#include "Condition/Repair.h"
#include "Core/TraceLog/TraceLog.h"
#include "UI/Repair/Workbench/SpareMods.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <format>
#include <numeric>
#include <string>

namespace Workbench
{
	namespace
	{
		using Condition::FULL_TENTHS;
		using Condition::TENTHS_PER_PERCENT;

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

		// An end, the spare worked alone, as LandingOf gives it.
		[[nodiscard]] Landing EndOf(const Spare& a_spare)
		{
			Landing out;
			out.before = a_spare.shown;
			out.landing = a_spare.landing;
			out.mended = a_spare.mended;
			out.steps = a_spare.gain;
			out.shown = out.landing >= FULL_TENTHS ? static_cast<std::int32_t>(FULL_TENTHS) : out.before;
			return out;
		}
	}

	// -----------------------------------------------------------------------
	// The shares
	// -----------------------------------------------------------------------

	std::optional<Shares> SharesOf(const Selection& a_item, const Priced& a_priced, const Spare& a_whole)
	{
		std::vector<std::uint32_t> every;
		for (const auto& mod : a_whole.mods) {
			every.push_back(mod.FormID());
		}
		const auto keptAll = SpareOn(a_item, a_priced, a_whole.extra, every);
		if (!keptAll) {
			return std::nullopt;
		}

		Shares out;
		out.from = std::min(a_item.tenths, FULL_TENTHS);
		out.keptAll = EndOf(*keptAll);
		out.whole = EndOf(a_whole);
		out.mods = std::move(every);

		// What the mods add together. When the whole spare pays for more than
		// the item misses, the part of the mods' worth the item needs fills it.
		const auto added = static_cast<std::uint64_t>(std::max(out.whole.before - out.keptAll.before, 0));
		auto       total = added;
		const auto full = PriceOfSteps(a_priced, out.from, Repair::PercentFrom(FULL_TENTHS - out.from));
		if (added > 0 && a_whole.worth > keptAll->worth && a_whole.worth > full) {
			const auto need = std::max(full - keptAll->worth, 1.0);
			const auto more = std::ceil(static_cast<double>(added * (a_whole.worth - keptAll->worth)) / need);
			total = std::max(added, static_cast<std::uint64_t>(more));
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
		for (const auto share : ShareOut(total, weights)) {
			out.shares.push_back(static_cast<std::uint32_t>(share));
		}

		if (Trace::IsOpen()) {
			std::string listed;
			for (std::size_t i = 0; i < a_whole.mods.size(); i++) {
				listed += std::format("{:s}{:s} {:.1f} (weight {:d})", i == 0 ? ": " : ", ", a_whole.mods[i].name, AsPercent(out.shares[i]), weights[i]);
			}
			Trace::Line("menu", "Workbench shares {:.1f}% among {:d} mods of {:s}, handing out {:.1f}%, from {:.1f}% to {:.1f}%{:s}{:s}",
				AsPercent(static_cast<std::int64_t>(added)), a_whole.mods.size(), a_whole.name, AsPercent(static_cast<std::int64_t>(total)),
				AsPercent(out.keptAll.before), AsPercent(out.whole.before), listed,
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
		const auto usedUp = static_cast<std::size_t>(std::ranges::count(kept, false));
		if (usedUp == 0) {
			return a_shares.keptAll;
		}
		if (usedUp == kept.size()) {
			return a_shares.whole;
		}
		const auto    added = std::max(a_shares.whole.before - a_shares.keptAll.before, 0);
		std::uint32_t shared = 0;
		for (std::size_t i = 0; i < kept.size(); i++) {
			shared += kept[i] ? 0 : a_shares.shares[i];
		}

		Landing out;
		out.before = a_shares.keptAll.before + std::min(static_cast<std::int32_t>(shared), added);
		// At CND decimals Off the card gets the whole part, as a spare pays
		// whole steps, and LEAST_GAIN of them at least.
		auto raw = static_cast<std::uint32_t>(std::max(out.before, 0));
		if (Condition::Decimals() == Condition::CardDecimals::kOff) {
			raw = std::min(std::max(raw - raw % TENTHS_PER_PERCENT, a_shares.from + LEAST_GAIN * TENTHS_PER_PERCENT), FULL_TENTHS);
		}
		// A plan that fills the item pays the steps to full, rounded up as
		// GainOf counts them, 5 from 95.5%.
		const auto steps = raw >= FULL_TENTHS ? Repair::PercentFrom(FULL_TENTHS - a_shares.from) :
		                                        (raw - std::min(raw, a_shares.from)) / TENTHS_PER_PERCENT;
		const auto [least, most] = std::minmax(a_shares.keptAll.steps, a_shares.whole.steps);
		out.steps = std::clamp(steps, least, most);
		out.mended = Mends(raw);
		out.landing = out.mended ? FULL_TENTHS : raw;
		out.shown = out.landing >= FULL_TENTHS ? static_cast<std::int32_t>(FULL_TENTHS) : out.before;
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
}
