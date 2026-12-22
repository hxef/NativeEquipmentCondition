#pragma once

#include "Condition/Condition.h"
#include "Core/ListFolders.h"
#include "Core/Settings/Settings.h"
#include "UI/Inventory/ItemCard/ItemCard.h"
#include "UI/Mcm/Bridge.h"

#include "hxef/ListFiles.h"
#include "hxef/Mcm.h"

#include <algorithm>
#include <array>
#include <string_view>

// The hidden switches that hide rows of NEC's pages while a setting makes
// them moot, as hxef::Mcm::Hide says, in the table Hxef Core asks for.
// Private to this folder.
namespace Mcm
{
	// Whether anything repairs as a workbench does: the bench itself, or
	// REPAIR on the Pip-Boy's inspect screen, iPipboyRepair 1 or 2 as set.
	// When neither does, only traders repair.
	[[nodiscard]] inline bool BenchWayRepairs()
	{
		const auto pipboy = Settings::iPipboyRepair.GetValue();
		return Settings::bWorkbenchRepair.GetValue() || pipboy == 1 || pipboy == 2;
	}

	// The 6 CND steppers, 1 for each place that shows an item's condition.
	inline constexpr std::array CND_STEPS{ &Settings::iWeaponCnd, &Settings::iPowerArmorCnd, &Settings::iPickupCnd,
		&Settings::iQuickContainerCnd, &Settings::iApparelFigureCnd, &Settings::iItemCardCnd };

	// Whether any place shows condition as a_form.
	[[nodiscard]] inline bool AnyCndAt(Settings::Cnd a_form)
	{
		return std::ranges::any_of(CND_STEPS, [&](const Settings::CndStep* a_step) { return a_step->Form() == a_form; });
	}

	// Whether either penalty point marks a bar, from 0.01 to 0.99.
	[[nodiscard]] inline bool AnyPenaltyPoint()
	{
		return Condition::StartPercent(Condition::Kind::kWeapon) != 0 || Condition::StartPercent(Condition::Kind::kArmor) != 0;
	}

	// Whether a place that can draw the penalty mark shows a bar, the item
	// card's counted only with a_card. The quick container's meter never
	// draws it, the Pickup CND bar only while Pickup CND penalty mark is on,
	// and the item card's bar always draws its own mark, a gap through the
	// fill or a faint line past it.
	[[nodiscard]] inline bool MarkedBarShows(bool a_card = true)
	{
		return std::ranges::any_of(CND_STEPS, [&](const Settings::CndStep* a_step) {
			return a_step != &Settings::iQuickContainerCnd && (a_card || a_step != &Settings::iItemCardCnd) &&
			       (a_step != &Settings::iPickupCnd || Settings::bPickupPenaltyMark.GetValue()) &&
			       a_step->Form() == Settings::Cnd::kBar;
		});
	}

	// Jams start at shows while the jam chance is above 0, the 2 price
	// switches while Price drop when worn is above 0, since at 0 every item
	// keeps its full price, Perk lock and Lock spares too while Lock repairs
	// is not Off, and Supplies only from and Supplies count as components
	// while Servicing supplies is above 0. An iRepairLock of 3 or -1 locks
	// as By its mods does, so only 0 hides them.
	// The 9 rows that tune paid repairs show while Workbench repair cost is
	// above 0, since at 0 every repair is a free MEND and no repair box
	// opens, see FreeRepairs in
	// UI/Repair/Workbench/Bench.h, and while something repairs as a workbench
	// does. The Maintenance header hides with them, as no row is left under
	// it. Workbench repair cost and the Repair with spares section show only
	// while something repairs so too, and Repair box opens on only while a
	// levels box can open, at the bench or as Workbench in the Pip-Boy. Lock
	// spares too also hides while Spare repair is off, by its config.json
	// row, and so do Keep spare mods and Spare mod rows. Spare mod rows shows
	// only while Keep spare mods opens a box, at Choose mods to use up or
	// to keep. The Penalty mark section shows while either penalty point
	// marks a bar, from 0.01 to 0.99, and a place that draws the mark shows a
	// bar, the Pickup CND bar only while Pickup CND penalty mark is on.
	// Pickup CND penalty mark shows while Pickup CND is at Bar and either
	// penalty point is from 0.01 to 0.99, and refreshes the menu, since the
	// Penalty mark section counts it. Penalty mark as a line also needs a bar
	// other than the item card's, since the card's bar always draws its own
	// mark. Its 2 points sit on the Weapons and the Armor page, so the
	// section's id names the first, and both sliders refresh the menu.
	// At Off each CND stepper hides the rows of its place, and at any form
	// but Bar the rows that size or flip a bar. A word switch shows at Bar and
	// Percent, the quick container's and the apparel figure's only at
	// Percent, since their bars have no word. Weapon CND percent in 1 line
	// shows only while Weapon CND is at Percent with its word shown, since
	// without the word the percent is always 1 line. A part left
	// to another mod leaves its stepper at Off in memory, see Gate::SetOff, so
	// its Bar rows hide too and a block's note leaves them out. The 3 item
	// card switches hide while Item card CND is Off, and CND decimals while no
	// place shows a percent and no repair box can open, at a workbench, in
	// the Pip-Boy or at a trader. CND column in UI replacer lists shows only
	// after a list with columns opened this session, see
	// ItemCard::ColumnOffered, and while it is on there, the column's number
	// keeps CND decimals shown. REPAIR on the RENAME key shows only while
	// Workbench repairs is on. The UI page's Food section and its 3 rows
	// show only while Food spoils is on. The last row is the HUD bar
	// sliders' place, which iWeaponCnd:Placed hides until the HUD has
	// measured the bar, so the 2 sliders leave the Weapon CND block's grey
	// note while their rows hide. MCM asking for it never put the highlight
	// back, so it keeps no page. Nor does lists:Any, which shows the main
	// page's line that counts the .ini lists only while the last reads took
	// a line or left one out.
	inline constexpr hxef::Mcm::Hide HIDES[]{
		{ "fJamChance:Jams"sv, [] { return Settings::fJamChance.GetValue() > 0.0F; }, hxef::Mcm::HideRows<&Settings::fJamStart> },
		{ "fValueExponent:Prices"sv, [] { return Settings::fValueExponent.Held() > 0.0F; },
			hxef::Mcm::HideRows<&Settings::bFusionCorePricesFollowCharge, &Settings::bPowerArmorPricesFollowCondition> },
		{ "iRepairLock:Lock"sv, [] { return Settings::iRepairLock.GetValue() != 0; }, hxef::Mcm::HideRows<&Settings::iPerkLock, &Settings::bLockSpares> },
		{ "iRepairSupplies:Supplies"sv, [] { return Settings::iRepairSupplies.GetValue() > 0; }, hxef::Mcm::HideRows<&Settings::fSuppliesOnlyFrom, &Settings::bSuppliesCountAsComponents> },
		{ "bWorkbenchRepair:Levels"sv, [] { return Settings::bWorkbenchRepair.GetValue() || Settings::iPipboyRepair.GetValue() == 2; },
			hxef::Mcm::HideRows<&Settings::iRepairBoxRow> },
		{ "bWorkbenchRepair:Repairs"sv, BenchWayRepairs,
			hxef::Mcm::HideRows<&Settings::fBenchCostMult, &Settings::bSpareRepair, &Settings::fSpareWorthMult, &Settings::fSpareMinimum, &Settings::iUnscrappableSpares, &Settings::iKeepSpareMods, &Settings::iSpareModRows> },
		{ "iKeepSpareMods:Choose"sv, [] { return Settings::KeepSpareModsAsks(Settings::iKeepSpareMods.GetValue()); },
			hxef::Mcm::HideRows<&Settings::iSpareModRows> },
		{ "fBenchCostMult:Paid"sv, [] { return Settings::fBenchCostMult.Held() > 0.0F && BenchWayRepairs(); },
			hxef::Mcm::HideRows<&Settings::fFreeMendFrom, &Settings::iRepairSupplies, &Settings::bSuppliesCountAsComponents, &Settings::fSuppliesOnlyFrom, &Settings::iRepairLock, &Settings::iPerkLock, &Settings::iPerkComponentDiscount, &Settings::bLockSpares, &Settings::iRepairBoxRow> },
		{ "fWeaponPenaltyStart:Marks"sv, [] { return AnyPenaltyPoint() && MarkedBarShows(); },
			hxef::Mcm::HideRows<&Settings::fPenaltyMarkWidth, &Settings::bPenaltyMarkAsLine> },
		{ "bPenaltyMarkAsLine:Notches"sv, [] { return MarkedBarShows(false); }, hxef::Mcm::HideRows<&Settings::bPenaltyMarkAsLine> },
		{ "iWeaponCnd:Shown"sv, [] { return Settings::iWeaponCnd.Form() != Settings::Cnd::kOff; },
			hxef::Mcm::HideRows<&Settings::fHudBarX, &Settings::fHudBarY, &Settings::bHudBarHidesWithCounter, &Settings::bHudBarStandsAlone, &Settings::bHudBarShowsWord> },
		{ "iWeaponCnd:Bar"sv, [] { return Settings::iWeaponCnd.Form() == Settings::Cnd::kBar; },
			hxef::Mcm::HideRows<&Settings::fHudBarLength, &Settings::fHudBarThickness, &Settings::bHudBarFlipped> },
		{ "iWeaponCnd:Percent"sv, [] { return Settings::iWeaponCnd.Form() == Settings::Cnd::kPercent && Settings::bHudBarShowsWord.GetValue(); },
			hxef::Mcm::HideRows<&Settings::bHudBarPercentOneLine> },
		{ "iPowerArmorCnd:Shown"sv, [] { return Settings::iPowerArmorCnd.Form() != Settings::Cnd::kOff; },
			hxef::Mcm::HideRows<&Settings::fPowerArmorBarX, &Settings::fPowerArmorBarY, &Settings::bPowerArmorBarShowsWord> },
		{ "iPowerArmorCnd:Bar"sv, [] { return Settings::iPowerArmorCnd.Form() == Settings::Cnd::kBar; },
			hxef::Mcm::HideRows<&Settings::fPowerArmorBarLength, &Settings::fPowerArmorBarThickness, &Settings::bPowerArmorBarFlipped> },
		{ "iPickupCnd:Shown"sv, [] { return Settings::iPickupCnd.Form() != Settings::Cnd::kOff; },
			hxef::Mcm::HideRows<&Settings::fPickupBarX, &Settings::fPickupBarY, &Settings::bPickupBarShowsWord> },
		{ "iPickupCnd:Bar"sv, [] { return Settings::iPickupCnd.Form() == Settings::Cnd::kBar; },
			hxef::Mcm::HideRows<&Settings::fPickupBarLength, &Settings::fPickupBarThickness, &Settings::bPickupBarFlipped> },
		{ "bPickupPenaltyMark:Marks"sv, [] { return Settings::iPickupCnd.Form() == Settings::Cnd::kBar && AnyPenaltyPoint(); },
			hxef::Mcm::HideRows<&Settings::bPickupPenaltyMark> },
		{ "iItemCardCnd:Shown"sv, [] { return Settings::iItemCardCnd.Form() != Settings::Cnd::kOff; },
			hxef::Mcm::HideRows<&Settings::bCardWearRate, &Settings::bPowerArmorCardCnd, &Settings::bCndColumn> },
		{ "iQuickContainerCnd:Shown"sv, [] { return Settings::iQuickContainerCnd.Form() != Settings::Cnd::kOff; },
			hxef::Mcm::HideRows<&Settings::bQuickContainerCndAtRight> },
		{ "iQuickContainerCnd:Bar"sv, [] { return Settings::iQuickContainerCnd.Form() == Settings::Cnd::kBar; },
			hxef::Mcm::HideRows<&Settings::bQuickContainerBarFlipped> },
		{ "iQuickContainerCnd:Percent"sv, [] { return Settings::iQuickContainerCnd.Form() == Settings::Cnd::kPercent; },
			hxef::Mcm::HideRows<&Settings::bQuickContainerShowsWord> },
		{ "iItemCardCnd:Bar"sv, [] { return Settings::iItemCardCnd.Form() == Settings::Cnd::kBar; },
			hxef::Mcm::HideRows<&Settings::fItemCardBarThickness, &Settings::bItemCardBarFlipped> },
		{ "iApparelFigureCnd:Bar"sv, [] { return Settings::iApparelFigureCnd.Form() == Settings::Cnd::kBar; },
			hxef::Mcm::HideRows<&Settings::fPipboyBarThickness, &Settings::bPipboyBarFlipped> },
		{ "iApparelFigureCnd:Percent"sv, [] { return Settings::iApparelFigureCnd.Form() == Settings::Cnd::kPercent; },
			hxef::Mcm::HideRows<&Settings::bApparelFigureShowsWord> },
		{ "iCndDecimals:Numbers"sv,
			[] {
				return AnyCndAt(Settings::Cnd::kPercent) || BenchWayRepairs() || Settings::bVendorRepair.GetValue() ||
				       (Settings::iItemCardCnd.Form() != Settings::Cnd::kOff && Settings::bCndColumn.GetValue() && ItemCard::ColumnOffered());
			},
			hxef::Mcm::HideRows<&Settings::iCndDecimals> },
		{ "bCndColumn:Offered"sv, [] { return ItemCard::ColumnOffered(); }, hxef::Mcm::HideRows<&Settings::bCndColumn> },
		{ "bWorkbenchRepair:Bench"sv, [] { return Settings::bWorkbenchRepair.GetValue(); }, hxef::Mcm::HideRows<&Settings::bRepairOnRenameKey> },
		{ "bFoodSpoils:Food"sv, [] { return Settings::bFoodSpoils.GetValue(); },
			hxef::Mcm::HideRows<&Settings::iFoodStacks, &Settings::bSpoiledFoodFaded, &Settings::bFridgeIcon> },
		{ "iWeaponCnd:Placed"sv, HudBarPlaced, hxef::Mcm::HideRows<&Settings::fHudBarX, &Settings::fHudBarY>, false },
		{ "lists:Any"sv, [] { return hxef::ListFiles::Last(ListFolders::ALL).Any(); }, {}, false },
	};
}
