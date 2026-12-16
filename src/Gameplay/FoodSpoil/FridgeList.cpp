#include "Gameplay/FoodSpoil/Food.h"

#include "Core/ListFolders.h"
#include "Core/TraceLog/TraceLog.h"

#include "hxef/ListFiles.h"
#include "hxef/Snapshot.h"

#include <algorithm>
#include <format>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace FoodSpoil
{
	namespace
	{
		// -------------------------------------------------------------------
		// The lines
		// -------------------------------------------------------------------

		void Say(const std::string& a_line)
		{
			SayListLine(LogPart::kFridges, a_line);
		}

		constexpr hxef::ListFiles::List LIST{ ListFolders::FRIDGE, "counts no container as a fridge", "", Say };

		// 1 line into a_ids, said in NEC.food.log. Only a container counts, never
		// a door, a static or an activator that looks like a fridge, and any
		// other line is a fault, so it counts as skipped. a_mine holds what the
		// file named so far, for its summary.
		void Take(const hxef::ListFiles::Line& a_line, hxef::ListFiles::Faults& a_faults, std::vector<RE::TESFormID>& a_ids,
			std::vector<RE::TESFormID>& a_mine)
		{
			const auto id = a_line.form.formID;
			if (!a_line.form.Is(RE::ENUM_FORM_ID::kCONT)) {
				a_faults.Add(std::format("{:s} line {:d}: {:s} is not a container, so NEC skips it.", a_line.file, a_line.number, Trace::Form{ &a_line.form }));
				return;
			}
			a_ids.push_back(id);
			if (std::ranges::find(a_mine, id) == a_mine.end()) {
				a_mine.push_back(id);
			}
		}

		// -------------------------------------------------------------------
		// The list
		// -------------------------------------------------------------------

		// Sorted form IDs, read from other threads.
		hxef::Snapshot<std::vector<RE::TESFormID>> g_list;
	}

	void LoadFridges()
	{
		std::vector<RE::TESFormID> ids;
		std::vector<RE::TESFormID> mine;
		hxef::ListFiles::Read(LIST, [&](const hxef::ListFiles::Line& a_line, hxef::ListFiles::Faults& a_faults) { Take(a_line, a_faults, ids, mine); },
			[&](std::string_view a_file) {
				NoteFile(LogPart::kFridges,
					std::format("{:s}: NEC counts {:d} {:s}.", a_file, mine.size(), mine.size() == 1 ? "container as a fridge" : "containers as fridges"));
				mine.clear();
			});

		std::ranges::sort(ids);
		const auto [first, last] = std::ranges::unique(ids);
		ids.erase(first, last);
		g_list.Publish(std::make_shared<const std::vector<RE::TESFormID>>(std::move(ids)));
	}

	void UnloadFridges()
	{
		g_list.Publish(nullptr);
	}

	bool IsFridge(const RE::TESForm& a_base)
	{
		const auto list = g_list.Get();
		return list && std::ranges::binary_search(*list, a_base.formID);
	}
}
