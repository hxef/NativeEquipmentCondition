#include "UI/Repair/Workbench/Lists.h"

#include "Core/Parts.h"
#include "UI/Repair/Workbench/Bench.h"
#include "UI/Repair/Workbench/Display.h"
#include "UI/Repair/Workbench/Workbench.h"

#include "hxef/Patch/Patch.h"

#include <cstddef>
#include <cstdint>

namespace Workbench
{
	namespace
	{
		// What the game does before this, which every hook calls straight away
		// while the bench does not repair, see Repairs, or its own place is
		// off.
		REL::Relocation<void (*)(RE::ExamineMenu*, std::int32_t)> _UpdateItemList;
		REL::Relocation<void (*)(RE::ExamineMenu*)>               _UpdateModSlotList;
		REL::Relocation<void (*)(RE::ExamineMenu*)>               _UpdateModChoiceList;

		// Whether each of the 3 slots still runs, see hxef::Patch::PatchSlot. The
		// item list hook asks Runs first, see WAIT_PLACES in Core/Places.cpp.
		hxef::Patch::LinkBase g_itemListLink;
		hxef::Patch::LinkBase g_modSlotsLink;
		hxef::Patch::LinkBase g_modChoicesLink;

		// Where the bench's rebuild of its item list hands the new rows to
		// Flash, which draws them and puts the highlight back on the item it
		// was on, or on the nearest row shown. Its hook asks Runs first, see
		// WAIT_PLACES in Core/Places.cpp.
		constexpr hxef::Patch::CallSite REFRESH_SITE{ hxef::Patch::AE{ 2223054, 0x245 }, hxef::Patch::OG{ 1509036, 0x312 }, "item list refresh" };

		// The bench while it rebuilds its item list. The bench is a menu, so
		// only its own thread comes here.
		RE::ExamineMenu* g_rebuilding{ nullptr };

		hxef::Patch::Link<bool(Scaleform::GFx::Value::ObjectInterface*, void*, Scaleform::GFx::Value*, const char*,
			const Scaleform::GFx::Value*, std::size_t, bool)>
			g_refreshLink;

		// The bench's own inventory, rebuilt, see RefreshItemListHk. The
		// inspect screen, for an item picked up or looked at from the Pip-Boy,
		// is the same menu and lists nothing for repairs, so its rows go as
		// they are and a long inventory costs it no more time. It asks
		// Repairs, not BenchRepairs, since the rebuild also fades the rows
		// the mod lock closes, which holds with workbench repairs off.
		void UpdateItemListHk(RE::ExamineMenu* a_menu, std::int32_t a_selected)
		{
			if (!g_itemListLink.Runs() || !Repairs() || !a_menu || a_menu->inspectMode) {
				_UpdateItemList(a_menu, a_selected);
				return;
			}
			g_rebuilding = a_menu;
			_UpdateItemList(a_menu, a_selected);
			g_rebuilding = nullptr;
		}

		// The new rows on their way to Flash. Every worn item the bench left
		// out is listed after all and every item too worn to modify is faded
		// first, so the list is drawn once and the highlight comes back to a
		// listed row as to any other. Listed any later, the row would still be
		// hidden as the highlight came back, which moves it off a hazmat suit
		// just repaired. The power armor station runs the same rebuild without
		// the hook above, and its rows go as they are.
		bool RefreshItemListHk(Scaleform::GFx::Value::ObjectInterface* a_interface, void* a_data, Scaleform::GFx::Value* a_result,
			const char* a_name, const Scaleform::GFx::Value* a_args, std::size_t a_count, bool a_isDisplayObject)
		{
			if (g_refreshLink.Runs() && g_rebuilding && Repairs()) {
				MarkWorn(g_rebuilding);
			}
			return g_refreshLink(a_interface, a_data, a_result, a_name, a_args, a_count, a_isDisplayObject);
		}

		// An item too worn to modify is given no slots at all.
		void UpdateModSlotListHk(RE::ExamineMenu* a_menu)
		{
			_UpdateModSlotList(a_menu);
			if (Repairs() && g_modSlotsLink.Live() && a_menu && Selected(a_menu).TooWorn()) {
				Clear(a_menu, a_menu->modSlotList);
			}
		}

		// The mods behind a slot, greyed for an item too worn to modify. The
		// bench can fill this list without going through the slots, so it is
		// greyed even though the slot list is empty.
		void UpdateModChoiceListHk(RE::ExamineMenu* a_menu)
		{
			_UpdateModChoiceList(a_menu);
			if (Repairs() && g_modChoicesLink.Live() && a_menu && Selected(a_menu).TooWorn()) {
				Dim(a_menu, a_menu->modChoiceList, "mod"sv);
			}
		}
	}

	void InstallLists()
	{
		const auto& menu = RE::ExamineMenu::VTABLE[0];

		_UpdateItemList = hxef::Patch::PatchSlot(menu, { 0x2F, 0x2F }, UpdateItemListHk, "bench item list", Part::kBenchLists, true,
			&g_itemListLink).value_or(0);
		_UpdateModSlotList = hxef::Patch::PatchSlot(menu, { 0x3E, 0x3E }, UpdateModSlotListHk, "bench mod slots", Part::kBenchLists, true,
			&g_modSlotsLink).value_or(0);
		_UpdateModChoiceList = hxef::Patch::PatchSlot(menu, { 0x3F, 0x3F }, UpdateModChoiceListHk, "bench mod choices", Part::kBenchLists, true,
			&g_modChoicesLink).value_or(0);

		hxef::Patch::PatchCall(REFRESH_SITE, Scaleform::ID::GFx::Value::Invoke,
			reinterpret_cast<std::uintptr_t>(&RefreshItemListHk), g_refreshLink, Part::kBenchLists);
	}
}
