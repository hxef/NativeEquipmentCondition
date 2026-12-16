#include "Condition/Excluded.h"

#include "Condition/Condition.h"
#include "Core/ListFolders.h"
#include "Core/TraceLog/TraceLog.h"

#include "hxef/ListFiles.h"
#include "hxef/Snapshot.h"

#include <algorithm>
#include <atomic>
#include <format>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

namespace Excluded
{
	namespace
	{
		// -------------------------------------------------------------------
		// The lines
		// -------------------------------------------------------------------

		constexpr hxef::ListFiles::List LIST{ ListFolders::EXCLUDE, "leaves no item alone", "" };

		// 1 line of a file into a_ids, said in NEC.log. A line that names no
		// weapon or armor is a fault, so it counts as skipped. a_mine holds
		// what the file left alone so far, for its summary.
		void Take(const hxef::ListFiles::Line& a_line, hxef::ListFiles::Faults& a_faults, std::vector<RE::TESFormID>& a_ids,
			std::vector<RE::TESFormID>& a_mine)
		{
			const auto& form = a_line.form;
			const auto        id = form.formID;
			const Trace::Form name{ &form };
			if (!form.IsWeapon() && !form.Is(RE::ENUM_FORM_ID::kARMO)) {
				a_faults.Add(std::format("{:s} line {:d}: {:s} is not a weapon or armor, so NEC skips it.", a_line.file, a_line.number, name));
				return;
			}

			// Kept even when the kind leaves it out today, since armor's rule
			// is measured again at every save load.
			a_ids.push_back(id);
			if (const auto* why = Condition::KindWhyNoCondition(static_cast<const RE::TESBoundObject&>(form))) {
				REX::INFO("{:s} line {:d}: {:s} takes no condition anyway, {:s}.", a_line.file, a_line.number, name, why);
			} else if (std::ranges::find(a_mine, id) == a_mine.end()) {
				a_mine.push_back(id);
				REX::DEBUG("{:s} line {:d}: {:s} left alone.", a_line.file, a_line.number, name);
			}
		}

		// -------------------------------------------------------------------
		// The list
		// -------------------------------------------------------------------

		// Sorted form IDs, read from other threads, and whether it holds any.
		hxef::Snapshot<std::vector<RE::TESFormID>> g_list;
		std::atomic<bool>                    g_any{ false };
	}

	void Load()
	{
		std::vector<RE::TESFormID> ids;
		std::vector<RE::TESFormID> mine;
		hxef::ListFiles::Read(LIST, [&](const hxef::ListFiles::Line& a_line, hxef::ListFiles::Faults& a_faults) { Take(a_line, a_faults, ids, mine); },
			[&](std::string_view a_file) {
				REX::INFO("{:s}: NEC leaves {:d} {:s} alone.", a_file, mine.size(), mine.size() == 1 ? "item" : "items");
				mine.clear();
			});

		std::ranges::sort(ids);
		const auto [first, last] = std::ranges::unique(ids);
		ids.erase(first, last);
		const auto any = !ids.empty();
		g_list.Publish(any ? std::make_shared<const std::vector<RE::TESFormID>>(std::move(ids)) : nullptr);
		g_any.store(any, std::memory_order_relaxed);
	}

	void Unload()
	{
		g_any.store(false, std::memory_order_relaxed);
		g_list.Publish(nullptr);
	}

	bool Any()
	{
		return g_any.load(std::memory_order_relaxed);
	}

	bool Has(const RE::TESForm& a_form)
	{
		if (!Any()) {
			return false;
		}
		const auto list = g_list.Get();
		return list && std::ranges::binary_search(*list, a_form.formID);
	}
}
