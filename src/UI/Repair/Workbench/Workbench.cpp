#include "UI/Repair/Workbench/Workbench.h"

#include "Condition/Condition.h"
#include "Condition/CraftingPerks/CraftingPerks.h"
#include "Condition/Repair.h"
#include "Core/Settings/Settings.h"
#include "Core/Text/Text.h"
#include "Core/TraceLog/TraceLog.h"
#include "UI/Repair/RepairPrompt.h"
#include "UI/Repair/Workbench/Bench.h"
#include "UI/Repair/Workbench/Cost.h"
#include "UI/Repair/Workbench/Display.h"
#include "UI/Repair/Workbench/Inspect.h"
#include "UI/Repair/Workbench/Job.h"
#include "UI/Repair/Workbench/Label.h"
#include "UI/Repair/Workbench/Lists.h"
#include "UI/Repair/Workbench/Lock.h"
#include "UI/Repair/Workbench/OwnKey.h"
#include "UI/Repair/Workbench/Spares.h"
#include "UI/Repair/Workbench/Supplies.h"

#include "hxef/Box.h"
#include "hxef/Events.h"
#include "hxef/Forms.h"
#include "hxef/Hud.h"
#include "hxef/Movies.h"
#include "hxef/Patch/Patch.h"

#include <cstdint>
#include <format>
#include <string>
#include <string_view>

namespace Workbench
{
	namespace
	{
		using Params = Scaleform::GFx::FunctionHandler::Params;

		// -------------------------------------------------------------------
		// What the hooks stand in front of
		// -------------------------------------------------------------------

		// The sound the bench asks for when it turns the player away from the
		// mod slots, and the number Flash calls PlaySound by. Nothing else in
		// the menu asks for this sound. No sound in the game has this name, so
		// it plays nothing, and NEC only watches for it.
		constexpr const char* SLOTS_REFUSED = "UICancel";
		constexpr auto        PLAY_SOUND = static_cast<std::uintptr_t>(RE::WorkbenchMenuBase::CodeObjectFunction::kPlaySound);

		// What the game does before this, which every hook calls straight away
		// while its place or the repair is off. Of the 6 functions this file
		// patches on the bench's table, 3 are ones the weapon and armor benches
		// leave doing nothing or answer no to: OnSwitchBaseItem,
		// GetCanRepairSelectedItem and RepairSelectedItem. Each is what its
		// slot held before NEC: the vanilla function, or the hook of a DLL that
		// patched the slot first and hands the call on.
		REL::Relocation<bool (*)(RE::ExamineMenu*)>                _TryCreate;
		REL::Relocation<void (*)(RE::ExamineMenu*)>                _HighlightWeaponPart;
		REL::Relocation<void (*)(RE::ExamineMenu*, const Params&)> _Call;
		REL::Relocation<void (*)(RE::ExamineMenu*)>                _OnSwitchBaseItem;
		REL::Relocation<bool (*)(RE::ExamineMenu*)>                _GetCanRepairSelectedItem;
		REL::Relocation<void (*)(RE::ExamineMenu*)>                _RepairSelectedItem;

		// Whether each place still runs, see hxef::Patch::PatchSlot. The 3 places
		// behind the REPAIR button first.
		hxef::Patch::LinkBase g_switchLink;
		hxef::Patch::LinkBase g_canRepairLink;
		hxef::Patch::LinkBase g_repairLink;
		hxef::Patch::LinkBase g_tryCreateLink;
		hxef::Patch::LinkBase g_highlightLink;

		// -------------------------------------------------------------------
		// The 3 places behind the REPAIR button
		// -------------------------------------------------------------------

		// Whenever the movie switches the item the bench shows, which vanilla
		// does just before redrawing its buttons, and at every scrap. A list
		// mod may switch through every row as it reads them. The flag written
		// here is read by that redraw, see Announce.
		void OnSwitchBaseItemHk(RE::ExamineMenu* a_menu)
		{
			_OnSwitchBaseItem(a_menu);
			if (!Repairs() || !a_menu || !a_menu->menuObj.IsObject()) {
				return;
			}

			const auto selection = Selected(a_menu);
			Announce(a_menu, selection);

			if (selection.object) {
				const auto* repair = selection.Trifling() ? (OwnKey::SharedKey() ? "MEND" : "RENAME and MEND") : (OwnKey::SharedKey() ? "REPAIR" : "RENAME and REPAIR");
				const auto* offer = !selection.Worn() || !BenchRepairs() ? "RENAME" : repair;
				Trace::Line("menu", "Workbench highlighted {:s} at {:s}%, a stack of {:d}, offering {:s}",
					selection.Name(), Condition::CardText(selection.tenths), selection.count, offer);
			}
		}

		// Whether vanilla's REPAIR hint is live, asked whenever the inventory
		// buttons redraw with the flag up, so it asks the cheap question.
		// Which levels are worth offering waits for the press. The redraw has
		// just handed the bar its buttons, so this is also where REPAIR learns
		// to read MEND. While the bench does not repair the call goes on as it
		// came, see BenchRepairs.
		bool GetCanRepairSelectedItemHk(RE::ExamineMenu* a_menu)
		{
			if (!BenchRepairs()) {
				return _GetCanRepairSelectedItem(a_menu);
			}
			const auto selection = Selected(a_menu);
			Label(a_menu, selection);
			return !Above(selection).empty();
		}

		// Vanilla's REPAIR hint on T with the flag up, see BenchPress. NEC's
		// own key presses BenchPress itself, see OwnKey.h.
		void RepairSelectedItemHk(RE::ExamineMenu* a_menu)
		{
			if (!BenchRepairs()) {
				_RepairSelectedItem(a_menu);
				return;
			}
			BenchPress(a_menu, Selected(a_menu));
		}

		// -------------------------------------------------------------------
		// Building, and the part the bench colours
		// -------------------------------------------------------------------

		// What a build asks for, as the game prices it. A repair never passes
		// here, see Box.h.
		void TraceBuild(RE::ExamineMenu* a_menu)
		{
			const auto* choice = a_menu->QCurrentModChoiceData();
			if (!choice) {
				return;
			}

			std::string parts;
			if (choice->requiredItems) {
				for (const auto& part : *choice->requiredItems) {
					parts += std::format("{:s}{:d} {:s}", parts.empty() ? "" : ", ", part.second.i,
						part.first ? RE::TESFullName::GetFullName(*part.first) : "nothing"sv);
				}
			}

			// A mod at the weapon and armor benches and an object at the other
			// stations, a form either way.
			const RE::TESForm* made = choice->object;
			Trace::Line("menu", "Workbench asks to build {:s} [{:08X}] for {:s}",
				made ? RE::TESFullName::GetFullName(*made) : "nothing"sv, hxef::Forms::IdOf(made),
				parts.empty() ? "nothing"sv : std::string_view{ parts });
		}

		// Every BUILD, and the last check on an item too worn to modify, in
		// case its slot list is reached anyway.
		bool TryCreateHk(RE::ExamineMenu* a_menu)
		{
			if (Trace::IsOpen() && a_menu) {
				TraceBuild(a_menu);
			}
			if (!Repairs() || !g_tryCreateLink.Live()) {
				return _TryCreate(a_menu);
			}
			const auto selection = Selected(a_menu);
			if (selection.TooWorn()) {
				Trace::Line("menu", "Workbench refused to build on {:s} at {:s}%, below the {:d}% floor",
					selection.Name(), Condition::CardText(selection.tenths), ModifyFloor());
				return false;
			}
			return _TryCreate(a_menu);
		}

		// The bench colours the part of the item the highlighted slot belongs
		// to, reading the model in the viewer without looking, and there is
		// nothing there while the viewer is between models.
		void HighlightWeaponPartHk(RE::ExamineMenu* a_menu)
		{
			if (!Repairs() || !g_highlightLink.Live() || (a_menu && a_menu->GetCurrent3D())) {
				_HighlightWeaponPart(a_menu);
			}
		}

		// -------------------------------------------------------------------
		// The bench turning the player away
		// -------------------------------------------------------------------

		// Everything Flash asks code to do passes through here by number. The
		// one of interest is the cancel sound the bench asks for when it has
		// just turned the player away from the mod slots, the moment to say
		// why, and the only one, since the refusal happens inside the movie.
		// That holds however the player got there, MODIFY included, see
		// Display.h. The bench asks for the same sound for an item with no
		// slots, such as one listed only to be repaired, and that one is told
		// so whatever its condition, since a repair would open nothing.
		void CallHk(RE::ExamineMenu* a_menu, const Params& a_params)
		{
			_Call(a_menu, a_params);

			if (!Repairs() || reinterpret_cast<std::uintptr_t>(a_params.userData) != PLAY_SOUND ||
				a_params.argCount < 1 || !a_params.args || !a_params.args[0].IsString()) {
				return;
			}

			const std::string_view sound = a_params.args[0].GetString();
			if (sound != SLOTS_REFUSED) {
				return;
			}

			const auto selection = Selected(a_menu);
			if (NoModFits(selection)) {
				const auto said = Text::CannotModify();
				hxef::Hud::Line(said);
				Trace::Line("menu", "Workbench turned {:s} at {:s}% away from the mod slots, no mod fits it",
					selection.Name(), Condition::CardText(selection.tenths));
				return;
			}
			if (!selection.TooWorn()) {
				return;
			}

			const auto floor = ModifyFloor();
			const auto said = Text::TooDamaged(floor);
			hxef::Hud::Line(said);
			Trace::Line("menu", "Workbench turned {:s} at {:s}% away from the mod slots, below the {:d}% floor",
				selection.Name(), Condition::CardText(selection.tenths), floor);
		}
	}

	// -------------------------------------------------------------------
	// The press
	// -------------------------------------------------------------------

	void BenchPress(RE::ExamineMenu* a_menu, const Selection& a_selection)
	{
		Trace::Line("menu", "Workbench {:s} pressed on {:s} at {:s}%",
			a_selection.Trifling() ? "MEND" : "REPAIR", a_selection.Name(), Condition::CardText(a_selection.tenths));

		if (a_selection.Trifling()) {
			Mend(a_menu);
			return;
		}
		if (!a_selection.Worn()) {
			return;
		}

		const auto priced = PriceOf(a_selection);
		if (priced.units == 0) {
			// Read once, so the HUD message and the trace agree on naming a trader.
			const bool trader = Settings::bVendorRepair.GetValue();
			const auto said = Text::BenchCannotRepair(trader);
			hxef::Hud::Line(said);
			RE::UIUtils::PlayMenuSound(RepairPrompt::REFUSED_SOUND);
			Trace::Line("menu", "Workbench has nothing to rebuild {:s} from, so it {:s}", a_selection.Name(),
				trader ? "sent the player to a trader" : "refused the repair and named no trader");
			return;
		}

		// The repair lock, see Lock.h, turns the press away before any box
		// opens, or opens the box of spares.
		if (LockStops(a_selection, priced)) {
			return;
		}

		const auto above = Above(a_selection);
		const auto offered = Offered(a_selection, priced);
		if (offered.size() < above.size()) {
			Trace::Line("menu",
				"Workbench dropped {:d} of {:d} levels for {:s}, each costing what the level above it costs",
				above.size() - offered.size(), above.size(), a_selection.Name());
		}

		const auto spare = CarriesSpare(a_selection);
		if (offered.size() != 1 || spare) {
			AskWhichLevel(a_selection, priced, offered, spare);
			return;
		}

		const auto level = offered.front();
		Trace::Line("menu", "Workbench had only {:d}% worth offering, so it did not ask", level);
		hxef::Events::Later([level, priced] { Begin(OpenBench(), level, priced); });
	}

	// -------------------------------------------------------------------
	// Install and the bench movie
	// -------------------------------------------------------------------

	void Install()
	{
		const auto& menu = RE::ExamineMenu::VTABLE[0];

		// The 3 places behind vanilla's REPAIR hint, the flag, the grey and
		// the press, and the way out of NEC's own key, see OwnKey.h. No repair
		// runs through another place of the bench's, see Box.h. A cut at any
		// of them turns the repair and its mod lock off together, see Repairs.
		// NEC never hands the call on at 2 of them while the bench repairs,
		// see BenchRepairs. While bWorkbenchRepair is false they hand it on,
		// always to vanilla, see hxef::Patch::NEVER_HANDS_ON.
		const auto canRepair = hxef::Patch::PatchSlot(menu, { 0x32, 0x32 }, GetCanRepairSelectedItemHk, "bench can repair", NO_PART,
			hxef::Patch::NEVER_HANDS_ON, &g_canRepairLink);
		const auto switchItem = hxef::Patch::PatchSlot(menu, { 0x37, 0x37 }, OnSwitchBaseItemHk, "bench switch item", NO_PART, true, &g_switchLink);
		const auto repair = hxef::Patch::PatchSlot(menu, { 0x3A, 0x3A }, RepairSelectedItemHk, "bench repair", NO_PART, hxef::Patch::NEVER_HANDS_ON,
			&g_repairLink);
		_GetCanRepairSelectedItem = canRepair.value_or(0);
		_OnSwitchBaseItem = switchItem.value_or(0);
		_RepairSelectedItem = repair.value_or(0);

		// These 2 stand alone too. A skipped call there never costs a repair.
		_TryCreate = hxef::Patch::PatchSlot(menu, { 0x1B, 0x1B }, TryCreateHk, "bench try create", NO_PART, true, &g_tryCreateLink).value_or(0);
		_HighlightWeaponPart = hxef::Patch::PatchSlot(menu, { 0x28, 0x28 }, HighlightWeaponPartHk, "bench highlight part", NO_PART, true,
			&g_highlightLink).value_or(0);

		// Every repair reaches NEC through the slots above. This hook only
		// adds NEC's message once the engine's call is through, so it shows
		// whenever the call reaches NEC while repairs work, and another DLL mod
		// here takes nothing.
		_Call = hxef::Patch::PatchSlot(menu, { 0x01, 0x01 }, CallHk, "bench calls", Part::kBenchMessages).value_or(0);

		// The list places stand alone, see Lists.h. A skipped call there leaves
		// 1 list as the game draws it.
		InstallLists();

		// REPAIR on the Pip-Boy's inspect screen, see Inspect.h. It rides on
		// the 3 places behind the REPAIR button, so it says its line before
		// a cut there returns below. Its key place reads the bench's own key.
		const bool keyed = Inspect::Install(canRepair && switchItem && repair);

		// Tab and Escape on every repair box, a trader's too, alone as well. A
		// cut leaves each box its CANCEL button.
		hxef::Box::Install();

		CraftingPerks::SetBench(&BenchRepairs);
		CraftingPerks::SetLock(&RankOpensFrom);
		if (!canRepair || !switchItem || !repair) {
			REX::WARN("Workbenches stay as they were, with no repairs from NEC.");
			return;
		}
		if (!Settings::bWorkbenchRepair.GetValue()) {
			REX::INFO("Workbenches repair nothing, since bWorkbenchRepair is false.");
		} else {
			OwnKey::Say(keyed);
		}

		// As the settings stand at the start. The Settings line gives every
		// change from the MCM page. Worn gear reads 99.9% at most, or 99% at
		// CND decimals Off, so from 100 nothing is mended for free, and at Off
		// from 99.5 too.
		const auto freeFrom = FreeFromTenths();
		const auto mends = Condition::Decimals() == Condition::CardDecimals::kOff ?
		                       std::format("Condition from {:g}% is put right on the spot for nothing, so from {:d}% in whole numbers.", Settings::fFreeMendFrom.GetValue(), Repair::PercentFrom(freeFrom)) :
		                       std::format("Condition from {:s}% is put right on the spot for nothing.", Condition::PointText(freeFrom));
		const auto mend = FreeRepairs()                     ? std::string{ "Every repair is put right on the spot for nothing, since fBenchCostMult is 0." } :
		                  freeFrom < Condition::FULL_TENTHS ? mends :
		                                                      std::format("MEND is off, since fFreeMendFrom is {:g}.", Settings::fFreeMendFrom.GetValue());
		if (const auto floor = ModifyFloor(); floor > 0) {
			REX::INFO("The workbench modifies an item from {:d}% condition up. {:s}", floor, mend);
		} else {
			REX::INFO("The workbench modifies an item at any condition, since iModdingFrom is 0. {:s}", mend);
		}
		std::string levels;
		for (const auto level : Repair::LEVELS) {
			levels += std::format("{:s}{:d}%", levels.empty() ? "" : " ", level);
		}
		REX::INFO("The workbench repairs weapons and armor to {:s}", levels);
		REX::INFO("Before any crafting perk, an item at nothing owes {:.2f} of what it is built from, and at each level {:s}",
			Repair::Debt(0, Scaled(WRECK_MULTIPLE)), Repair::Ladder(Scaled(WRECK_MULTIPLE)));
		REX::INFO("The whole of a crafting perk brings that {:.2f} down to {:.2f}",
			Scaled(WRECK_MULTIPLE), Scaled(CraftingPerks::SkilledMultiple()));
		Supplies::Say();
		SayLock();
	}

	void Load()
	{
		if (Repairs()) {
			Supplies::SayMissing();
		}
	}

	bool Repairs()
	{
		return g_switchLink.Live() && g_canRepairLink.Live() && g_repairLink.Live();
	}

	bool BenchRepairs()
	{
		return Repairs() && Settings::bWorkbenchRepair.GetValue();
	}

	void OnMovieLoaded(Scaleform::GFx::Movie& a_movie, std::string_view a_file)
	{
		if (hxef::Movies::IsMovie(a_file, "ExamineMenu.swf"sv)) {
			ForgetListed();
			ForgetWord();
			Inspect::Forget();
			OwnKey::Forget();
			WatchEquipped(a_movie);
		}
	}
}
