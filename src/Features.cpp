#include "Condition/ArmorWear/ArmorWear.h"
#include "Condition/CraftingPerks/CraftingPerks.h"
#include "Condition/Excluded.h"
#include "Condition/Materials/Materials.h"
#include "Condition/Provenance/Provenance.h"
#include "Condition/WeaponWear/WeaponWear.h"
#include "Condition/WearList/WearList.h"
#include "Core/Parts.h"
#include "Core/Settings/Settings.h"
#include "Gameplay/Aim/Aim.h"
#include "Gameplay/ArmorEvents.h"
#include "Gameplay/ArmorRating.h"
#include "Gameplay/BrokenEquip.h"
#include "Gameplay/CritMeter.h"
#include "Gameplay/FireRate/FireRate.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/HealthDamage/HealthDamage.h"
#include "Gameplay/InHand.h"
#include "Gameplay/ItemValue.h"
#include "Gameplay/Jam.h"
#include "Gameplay/Scrapping/Scrapping.h"
#include "Gameplay/SpawnCondition/SpawnCondition.h"
#include "Gameplay/WeaponEvents/WeaponEvents.h"
#include "Papyrus/Papyrus.h"
#include "UI/Hud/HudCondition/HudCondition.h"
#include "UI/Hud/HudParts/HudParts.h"
#include "UI/Hud/PickupBar/PickupBar.h"
#include "UI/Hud/PowerArmorCondition/PowerArmorCondition.h"
#include "UI/Hud/QuickContainer/QuickContainer.h"
#include "UI/InspectPrice.h"
#include "UI/Inventory/ItemCard/ItemCard.h"
#include "UI/Inventory/PaperDoll/PaperDoll.h"
#include "UI/Inventory/Pipboy.h"
#include "UI/LoadingTips.h"
#include "UI/PerkChart.h"
#include "UI/Repair/ConfirmScroll.h"
#include "UI/Repair/ConsoleRepair.h"
#include "UI/Repair/VendorRepair/VendorRepair.h"
#include "UI/Repair/Workbench/Workbench.h"

#include "hxef/Feature.h"
#include "hxef/Mcm.h"

#include <span>

namespace
{
	// -------------------------------------------------------------------
	// The features
	// -------------------------------------------------------------------

	// The menus show what spoiled food gives through places of the part for
	// eating it, and a part belongs to 1 row, so FoodSpoil's turn installs
	// both.
	void InstallFoodSpoil()
	{
		FoodSpoil::Install();
		ItemCard::PatchFoodEffects();
	}

	// Every feature, in the order they run. Install and Load run top to bottom
	// and Unload bottom to top, so a row that reads what a row above kept sits
	// below it.
	constexpr hxef::Feature FEATURES[]{
		// Condition: what condition is, and what repairing costs.

		// Which pieces of armor take a mod that adds protection, an effect or
		// a bonus, and which are skins. Which armor wears rests on it, and
		// Materials and CraftingPerks ask that as they load, so it comes
		// first.
		{ .name = "ArmorMods", .Load = ArmorWear::LoadMods, .Unload = ArmorWear::UnloadMods },
		// The weapons and armor a patch lists for NEC to leave alone. Every
		// row below asks which items wear, so it comes before them, and after
		// ArmorMods, which its NEC.log reason for a listed piece rests on.
		{ .name = "Excluded", .Load = Excluded::Load, .Unload = Excluded::Unload },
		// The wear, damage and protection a file in NEC/Wear sets by weapon,
		// piece of armor, mod or keyword. After Excluded, whose list its
		// NEC.log reason rests on.
		{ .name = "WearList", .Load = WearList::Load, .Unload = WearList::Unload },
		// What a weapon or a piece of armor is built from, read off the recipes
		// in the load order.
		{ .name = "Materials", .Load = Materials::Load, .Unload = Materials::Unload },
		// Which perk prices a repair. Reads the same recipes as Materials, so
		// it comes after.
		{ .name = "CraftingPerks", .part = Part::kPerks, .Install = CraftingPerks::Install, .Load = CraftingPerks::Load, .Unload = CraftingPerks::Unload },
		// What an ordinary weapon hits for, which every wear rate is measured
		// against.
		{ .name = "WeaponWear", .Load = WeaponWear::Load },
		// How armor wears, measured against the same ordinary weapon, so it
		// comes after.
		{ .name = "ArmorWear", .Load = ArmorWear::Load },
		// Where a weapon or a piece of armor came from, measured from every
		// leveled list and outfit. Only SpawnCondition uses it, and it measures
		// whatever the switch says, the areas unless fLootAreaEffect is off.
		{ .name = "Provenance", .Load = Provenance::Load, .Unload = Provenance::Unload },
		// How far a trader, an NPC record or a faction repairs a kind, as a
		// player sets it by hand. Read whatever Trader repairs says.
		{ .name = "TraderList", .Load = VendorRepair::TraderList::Load, .Unload = VendorRepair::TraderList::Unload },

		// Gameplay: hooks that change play.

		// Wear on every shot and every blow of a weapon, whoever holds it.
		{ .name = "WeaponEvents", .part = Part::kGunWear, .Install = WeaponEvents::Install, .Load = WeaponEvents::Load, .Unload = WeaponWear::ForgetOwed },
		// Wear on the armor a blow lands on, whoever wears it.
		{ .name = "ArmorEvents", .Load = ArmorEvents::Load },
		// A worn weapon does less damage.
		{ .name = "HealthDamage", .part = Part::kDamage, .Install = HealthDamage::Install },
		// A worn piece of armor protects less.
		{ .name = "ArmorRating", .part = Part::kArmor, .Install = ArmorRating::Install },
		// A broken item comes off when asked and goes on only once repaired.
		{ .name = "BrokenEquip", .part = Part::kBroken, .Install = BrokenEquip::Install },
		// A worn item is worth less, everywhere the game prints a price.
		{ .name = "ItemValue", .part = Part::kPrices, .Install = ItemValue::Install },
		// A worn item scraps into fewer components, at a workbench and in
		// workshop mode.
		{ .name = "Scrapping", .part = Part::kScrap, .Install = Scrapping::Install },
		// The condition of the weapon in the player's hands, measured once a
		// frame for the hooks below that run every frame.
		{ .name = "InHand", .Unload = InHand::Unload },
		// A worn automatic weapon fires slower, in anybody's hands.
		{ .name = "FireRate", .part = Part::kFireRate, .Install = FireRate::Install, .Unload = FireRate::Unload },
		// A worn weapon fills the VATS critical meter slower, and an NPC's worn
		// weapon lands fewer critical hits.
		{ .name = "CritMeter", .part = Part::kCritMeter, .Install = CritMeter::Install },
		// A worn gun spreads its shots wider, in anybody's hands, and the
		// crosshair and VATS follow.
		{ .name = "Accuracy", .part = Part::kAccuracy, .Install = Aim::InstallAccuracy, .Load = Aim::LoadAccuracy },
		// A worn gun loses damage sooner at range, in anybody's hands.
		{ .name = "Range", .part = Part::kRange, .Install = Aim::InstallRange },
		// A worn gun can jam.
		{ .name = "Jam", .part = Part::kJam, .Install = Jam::Install, .Load = Jam::Load, .Unload = Jam::Unload },
		// A weapon or a piece of armor spawns at a condition that suits where
		// it came from.
		{ .name = "SpawnCondition", .on = &Settings::bSpawnCondition, .part = Part::kSpawn, .Install = SpawnCondition::Install },
		// Food the player or a companion carried spoils with time. Food is
		// stamped at Worn loot's arrival door, so it rides on Worn loot.
		{ .name = "FoodSpoil", .on = &Settings::bFoodSpoils, .part = Part::kFood, .needs = Part::kSpawn, .Install = InstallFoodSpoil, .Load = FoodSpoil::Load, .Unload = FoodSpoil::Unload },

		// UI: what is drawn into Fallout 4's own menus.

		// A CND row on every item card, and a worn gun's fire rate, accuracy
		// and range wherever a menu shows or weighs them. Asks FireRate,
		// Accuracy and Range whether their patches are in, so it comes after.
		{ .name = "ItemCard", .part = Part::kCardCnd, .Install = ItemCard::Install, .OnMovieLoaded = ItemCard::OnMovieLoaded },
		// Faded names for worn out items in the Pip-Boy's lists.
		{ .name = "Pipboy", .OnMovieLoaded = Pipboy::OnMovieLoaded },
		// A CND bar over each body region of the Pip-Boy's paper doll.
		{ .name = "PaperDoll", .OnMovieLoaded = PaperDoll::OnMovieLoaded },
		// Every line of a perk's description on the level up perk chart, which
		// draws 2 on its own.
		{ .name = "PerkChart", .OnMovieLoaded = PerkChart::OnMovieLoaded },
		// What both CND readouts on the HUD share, on the stepper of their
		// part. Their colour targets go with the HUD menu they were made for.
		{ .name = "HudParts", .on = &Settings::iWeaponCnd, .part = Part::kHudBar, .Install = HudParts::Install, .Load = HudParts::Load },
		// The Weapon CND by the HUD's ammo counter.
		{ .name = "HudCondition", .on = &Settings::iWeaponCnd, .OnMovieLoaded = HudCondition::OnMovieLoaded },
		// The Power armor dash CND. It goes with the same part, and
		// iPowerArmorCnd shows it or not itself, see HudParts::Waiter.
		{ .name = "PowerArmorCondition", .on = &Settings::iWeaponCnd, .Load = PowerArmorCondition::Load, .OnMovieLoaded = PowerArmorCondition::OnMovieLoaded },
		// The Pickup CND under the name in the prompt of a weapon, armor or
		// food outside a container. Its hook asks iPickupCnd itself, as the
		// power armor dash asks iPowerArmorCnd, so the row has no stepper.
		{ .name = "PickupBar", .part = Part::kPickup, .Install = PickupBar::Install, .OnMovieLoaded = PickupBar::OnMovieLoaded },
		// Condition on the rows of the HUD's quick container.
		{ .name = "QuickContainer", .on = &Settings::iQuickContainerCnd, .part = Part::kQuick, .Install = QuickContainer::Install, .OnMovieLoaded = QuickContainer::OnMovieLoaded },
		// Repairing a worn weapon or piece of armor at its workbench, for
		// components.
		{ .name = "Workbench", .part = Part::kBench, .Install = Workbench::Install, .Load = Workbench::Load, .OnMovieLoaded = Workbench::OnMovieLoaded },
		// A long component list in a workbench's confirmation box shows more
		// rows and scrolls with the mouse wheel and the keys.
		{ .name = "ConfirmScroll", .on = &Settings::bConfirmScroll, .part = Part::kScroll, .Install = ConfirmScroll::Install },
		// Paying a trader who deals in weapons, armor or clothing to repair
		// one, for caps.
		{ .name = "VendorRepair", .on = &Settings::bVendorRepair, .part = Part::kTraderRepairs, .Install = VendorRepair::Install, .Load = VendorRepair::Load },
		// The inspect screen at a trader shows the price for the side the
		// item is on, where the game shows whichever side it priced last.
		{ .name = "InspectPrice", .on = &Settings::bInspectPrice, .part = Part::kInspect, .Install = InspectPrice::Install },
		// Setting the weapon in hand or the armor worn to any condition from
		// the console.
		{ .name = "ConsoleRepair", .part = Part::kSrm, .Install = ConsoleRepair::Install },
		// Loading screen tips about condition.
		{ .name = "LoadingTips", .on = &Settings::bLoadingTips, .part = Part::kTips, .Install = LoadingTips::Install, .Load = LoadingTips::Load, .Unload = LoadingTips::Unload },
		// The settings page in the Mod Configuration Menu, where it is
		// installed.
		{ .name = "Mcm", .OnMovieLoaded = hxef::Mcm::OnMovieLoaded },

		// Papyrus: the script NEC that other mods call.

		// NEC.log says whether NEC.pex belongs to this NEC.dll.
		{ .name = "Papyrus", .Load = Papyrus::Load, .Unload = Papyrus::Unload },
	};

	// -------------------------------------------------------------------
	// Checks on the table, while it compiles
	// -------------------------------------------------------------------

	// Every row that patches has a part of its own, so a place that names no
	// part has one, and a part's loss reads the same wherever it is asked.
	static_assert(hxef::RowsHaveParts(FEATURES));

	// Every .needs is the part of a row above it, so its places are settled
	// before the turn of the row that rides on it.
	static_assert(hxef::NeedsRowsAbove(FEATURES));

	// Of the rows on 1 switch or stepper, exactly 1 has a part, the one hxef::PartOf
	// gives.
	static_assert(hxef::SwitchesNamed(FEATURES));
}

std::span<const hxef::Feature> hxef::Features()
{
	return FEATURES;
}
