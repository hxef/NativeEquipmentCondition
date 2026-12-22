#include "UI/Repair/Workbench/SpareModBox.h"

#include "Condition/Condition.h"
#include "Condition/Materials/Loose.h"
#include "Core/Settings/Settings.h"
#include "Core/Text/Text.h"
#include "Core/TraceLog/TraceLog.h"
#include "UI/Repair/Columns/Columns.h"
#include "UI/Repair/RepairHint.h"
#include "UI/Repair/RepairPrompt.h"
#include "UI/Repair/Workbench/Bench.h"
#include "UI/Repair/Workbench/SpareBox.h"
#include "UI/Repair/Workbench/SpareShares.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace Workbench
{
	namespace
	{
		// The rows of the box: USE UP THE REST, then 1 per mod listed, then
		// KEEP THE REST and CANCEL. The highlight starts on the first mod.
		constexpr std::size_t USE_UP_ROW = 0;
		constexpr std::size_t FIRST_MOD_ROW = 1;

		// A row's cells: its name, a mod's value as a loose mod and its
		// number. Only the name is ever cut.
		constexpr std::size_t ROW_CELLS = 3;
		constexpr std::size_t NAME_CELL_OF_ROW = 0;

		// iSpareModRows at Result. Any other number is Change.
		constexpr std::int32_t ROWS_RESULT = 1;

		// The step from a_from to a_to as the box writes it, "-" before one
		// down and "+" before any other with a_plus.
		[[nodiscard]] std::string StepText(std::uint32_t a_from, std::uint32_t a_to, bool a_plus)
		{
			if (a_to < a_from) {
				return "-" + Condition::BoxText(a_from - a_to);
			}
			return (a_plus ? "+" : "") + Condition::BoxText(a_to - a_from);
		}

		// The number a row of the box ends with, the row bringing the item
		// from a_from to a_to, both in tenths. At Change it is the step,
		// +3.7% with a_plus, -4.2%, or 0.0% with no sign, which only a mod
		// that is free to keep reads: the mods still used up bring the item to
		// 100% without it. At Result it is a_to, the condition the repair
		// reaches, 64.2%. Both boxes write every row by it.
		[[nodiscard]] std::string RowNumber(std::uint32_t a_from, std::uint32_t a_to, bool a_plus)
		{
			return Text::SpareModGain(Settings::iSpareModRows.GetValue() == ROWS_RESULT ? Condition::BoxText(a_to) : StepText(a_from, a_to, a_plus));
		}

		// A mod row's answer: the mod, and where its pick brings the item.
		struct ModRow
		{
			std::uint32_t form{ 0 };
			std::string   name;
			std::uint32_t reached{ 0 };
		};

		// -------------------------------------------------------------------
		// The closing box
		// -------------------------------------------------------------------

		// The most mods the closing box names. No vanilla weapon or armor holds
		// as many, and past them the box counts the rest. Vanilla's message box
		// never scrolls, and 24 lines of text fit on screen: 3 for the longest
		// sentence, 2 for each mod with a long name and 1 for the count.
		constexpr std::size_t NAMED_BACK = 10;

		// "Combat Rifle is repaired to 100% condition. You get back:", then a
		// line for each of a_back, the priciest first, "Suppressor (33 caps)".
		[[nodiscard]] std::string ClosingText(std::string_view a_item, std::span<const Materials::LooseMod> a_back)
		{
			const auto priciest = PriciestFirst(a_back);
			const auto named = std::min(priciest.size(), NAMED_BACK);
			auto       out = Text::SpareModDone(a_item);
			for (std::size_t i = 0; i < named; i++) {
				out += '\n' + Text::SpareModBack(priciest[i]->name, priciest[i]->caps);
			}
			if (named < priciest.size()) {
				out += '\n' + Text::SpareModBackMore(priciest.size() - named);
			}
			return out;
		}

		// Asks for a repair to 100% that hands a_back back, with REPAIR, which
		// runs a_repair, and CANCEL, which runs a_cancelled.
		void AskClosing(std::string_view a_item, std::span<const Materials::LooseMod> a_back, std::function<void()> a_repair,
			std::function<void()> a_cancelled)
		{
			Trace::Line("menu", "Workbench closing box on {:s}: the item reaches 100.0% and {:d} mods come back", a_item, a_back.size());
			RepairPrompt::AskRows({}, ClosingText(a_item, a_back), { RepairHint::REPAIR_WORD },
				[repair = std::move(a_repair)](std::size_t) { repair(); }, std::move(a_cancelled));
		}
	}

	// -----------------------------------------------------------------------
	// The box that picks the mods
	// -----------------------------------------------------------------------

	void AskMods(RE::TESBoundObject& a_object, const RE::ExtraDataList* a_item, const RE::ExtraDataList* a_spare,
		const Priced& a_priced, std::vector<std::uint32_t> a_picked, KeepMods a_setting)
	{
		const auto gone = [&] {
			Trace::Line("menu", "Workbench found the item or the spare gone, so it asks again with nothing used");
			AskWhichSpare(a_object, a_item, a_priced);
		};
		const auto item = RepairsIn(OpenBench()) ? Held(a_object, a_item) : std::nullopt;
		const auto whole = item && item->Worn() ? SpareOn(*item, a_priced, a_spare) : std::nullopt;
		if (!whole) {
			gone();
			return;
		}

		// The mods listed are those not picked, 1 for each form ID picked.
		// The box that picks mods to use up keeps every mod listed until it
		// ends, the one that picks mods to keep keeps only the picks.
		const bool                       keep = a_setting == KeepMods::kChooseKeep;
		std::vector<Materials::LooseMod> listed;
		std::vector<std::uint32_t>       picked;
		std::vector<std::uint32_t>       rest;
		auto                             unmatched = a_picked;
		for (const auto& mod : whole->mods) {
			if (const auto it = std::ranges::find(unmatched, mod.FormID()); it != unmatched.end()) {
				unmatched.erase(it);
				picked.push_back(mod.FormID());
			} else {
				listed.push_back(mod);
				rest.push_back(mod.FormID());
			}
		}
		// The plans of KEEP THE REST and USE UP THE REST.
		auto keepRest = keep ? picked : rest;
		if (keep) {
			keepRest.insert(keepRest.end(), rest.begin(), rest.end());
		}
		const auto useUpRest = keep ? picked : std::vector<std::uint32_t>{};
		// The last mod listed leaves nothing to ask, so its pick ends the box.
		const auto& last = keep ? keepRest : useUpRest;
		if (listed.empty()) {
			Pick(a_object, a_item, a_spare, a_priced, last);
			return;
		}
		const auto shares = SharesOf(*item, a_priced, *whole);
		if (!shares) {
			gone();
			return;
		}

		const auto shown = [&](const std::vector<std::uint32_t>& a_plan) { return LandingOf(*shares, a_plan).landing; };
		const auto use = [object = &a_object, a_item, a_spare, priced = a_priced](std::string_view a_by, const std::vector<std::uint32_t>& a_plan) {
			Trace::Line("menu", "Workbench mod box ends by {:s}", a_by);
			Pick(*object, a_item, a_spare, priced, a_plan);
		};
		// Nothing is used before the box ends, so CANCEL drops the picks.
		const auto cancelled = [object = &a_object, a_item, priced = a_priced] {
			Trace::Line("menu", "Workbench mod box closed with nothing used, back to the box of spares");
			AskWhichSpare(*object, a_item, priced);
		};
		// At Choose mods to keep keepRest is every mod whatever was picked, so
		// there the closing box comes at once or never.
		if (shown(keepRest) >= Condition::FULL_TENTHS) {
			AskClosing(item->Name(), listed, [use, keepRest] { use("REPAIR", keepRest); }, cancelled);
			return;
		}

		// The title is where the plan brings the item, and each row the step
		// 1 more pick makes from there: up by the mod's share as it is used
		// up, down as it is kept, see SpareShares.h for when the rows add up.
		const auto     title = shown(keep ? useUpRest : keepRest);
		Columns::Table table;
		table.kept = ROW_CELLS;
		table.name = NAME_CELL_OF_ROW;
		table.rows.push_back({ Text::SpareUseUpRest(), std::string{}, RowNumber(shown(keepRest), shown(useUpRest), true) });
		std::vector<ModRow> mods;
		for (std::size_t i = 0; i < listed.size(); i++) {
			auto with = keep ? picked : rest;
			if (keep) {
				with.push_back(rest[i]);
			} else {
				with.erase(with.begin() + static_cast<std::ptrdiff_t>(i));
			}
			const auto reached = shown(with);
			table.rows.push_back({ listed[i].name, Text::SpareModValue(listed[i].caps), RowNumber(title, reached, !keep) });
			mods.push_back({ rest[i], listed[i].name, reached });
		}
		auto* bench = OpenBench();
		auto  rows = Columns::Lay(bench ? bench->uiMovie.get() : nullptr, table, "Workbench mod box");
		rows.push_back(Text::SpareKeepRest());
		Trace::Line("menu", "Workbench mod box on {:s}, {:s}: {:d} mods listed, the item at {:.1f}%", item->Name(), keep ? "keep" : "use",
			listed.size(), AsPercent(title));

		const auto question = keep ? Text::SpareModKeepQuestion(item->Name(), Condition::BoxText(title)) :
		                             Text::SpareModQuestion(item->Name(), Condition::BoxText(title));
		RepairPrompt::AskRows({}, question, std::move(rows),
			[use, object = &a_object, a_item, a_spare, priced = a_priced, picks = std::move(a_picked), mods = std::move(mods), keepRest,
				useUpRest, keep, a_setting](std::size_t a_row) {
				if (a_row == USE_UP_ROW) {
					use("USE UP THE REST", useUpRest);
					return;
				}
				if (a_row - FIRST_MOD_ROW >= mods.size()) {
					use("KEEP THE REST", keepRest);
					return;
				}
				const auto& mod = mods[a_row - FIRST_MOD_ROW];
				Trace::Line("menu", "Workbench mod box {:s} {:s}, the item now at {:.1f}%", keep ? "keeps" : "uses up", mod.name,
					AsPercent(mod.reached));
				if (mods.size() == 1) {
					use("the last mod", keep ? keepRest : useUpRest);
					return;
				}
				auto more = picks;
				more.push_back(mod.form);
				AskMods(*object, a_item, a_spare, priced, std::move(more), a_setting);
			},
			cancelled, FIRST_MOD_ROW);
	}
}
