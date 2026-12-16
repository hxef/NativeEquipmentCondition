#pragma once

#include "Core/Parts.h"
#include "Core/Pieces.h"

#include "hxef/Parts.h"

#include <array>

// What each piece needs, and the part it belongs to, in the enum's order, for
// Hxef Core's PieceRows, see Pieces.cpp. Places.cpp and Parts.cpp check their
// tables against it while compiling. Which place is which piece is in
// Places.cpp. Private to Pieces.cpp, Places.cpp and Parts.cpp.
inline constexpr auto PIECES = [] {
	using enum Piece;
	using hxef::NO_PIECE;
	using hxef::Shown;

	return std::to_array<hxef::PieceRow>({
		{ NO_PIECE, NO_PART, Shown::kHidden },
		{ kBench, Part::kBench, Shown::kPart },
		// The bench's small places do nothing while it does not repair, and
		// each works by itself, see UI/Repair/Workbench/Workbench.cpp.
		{ kBenchDetails, Part::kBench, Shown::kHidden, { kBench }, true },
		// The perk text tells of a discount only the bench gives, see
		// CraftingPerks::SetBench.
		{ kPerksChart, Part::kPerks, Shown::kName, { kBench } },
		{ kPerksPipboy, Part::kPerks, Shown::kName, { kBench } },
		{ kGunWear, Part::kGunWear, Shown::kPart },
		{ kDmgMeleePhysical, Part::kDamage, Shown::kName },
		{ kDmgMeleeEnergy, Part::kDamage, Shown::kName },
		{ kDmgGunPhysical, Part::kDamage, Shown::kName },
		{ kDmgGunEnergy, Part::kDamage, Shown::kName },
		{ kDmgBlastPhysical, Part::kDamage, Shown::kName },
		{ kDmgBlastEnergy, Part::kDamage, Shown::kName },
		{ kDmgBlastObjects, Part::kDamage, Shown::kName },
		{ kDmgHitEffects, Part::kDamage, Shown::kName },
		{ kDmgBlastEffects, Part::kDamage, Shown::kName },
		{ kCardDmgPhysical, Part::kCardDamage, Shown::kName },
		{ kCardDmgEnergy, Part::kCardDamage, Shown::kName },
		// A card's effects read the condition the card pair notes, and its
		// blast the one display notes, see HealthDamage/Card.cpp.
		{ kCardDmgModEffects, Part::kCardDamage, Shown::kName, { kCardDmgEnergy } },
		{ kCardDmgOwnEffects, Part::kCardDamage, Shown::kName, { kCardDmgEnergy } },
		{ kCardDmgBlast, Part::kCardDamage, Shown::kName, { kCardDmgPhysical } },
		{ kArmorDr, Part::kArmor, Shown::kName },
		{ kArmorEnergyRad, Part::kArmor, Shown::kName },
		{ kArmorBestMark, Part::kArmor, Shown::kName },
		// The 3 AI calls each scale only the rating they read, see
		// ArmorRating.cpp.
		{ kArmorNpcRanking, Part::kArmor, Shown::kName, {}, true },
		{ kCardArmorMenus, Part::kCardArmor, Shown::kName },
		{ kCardArmorCompare, Part::kCardArmor, Shown::kName },
		{ kCardArmorPipboy, Part::kCardArmor, Shown::kName },
		{ kCardArmorDoll, Part::kCardArmor, Shown::kName },
		{ kBrokenTakeOff, Part::kBroken, Shown::kName },
		// The mark put back sets is read only by the equip pair's hooks.
		{ kBrokenPutBack, Part::kBroken, Shown::kName, { kBrokenTakeOff } },
		{ kPrices, Part::kPrices, Shown::kPart },
		{ kScrapBench, Part::kScrap, Shown::kName },
		{ kScrapWorkshop, Part::kScrap, Shown::kName },
		{ kFireRate, Part::kFireRate, Shown::kPart },
		// An NPC's gun and the firing sound read the shot that Gun wear from
		// firing's fire call notes.
		{ kFireRateNpcGuns, Part::kFireRate, Shown::kHidden, { kFireRate, kGunWear } },
		{ kFireSound, Part::kFireSound, Shown::kPart, { kFireRate, kGunWear } },
		{ kCritMeter, Part::kCritMeter, Shown::kPart },
		{ kNpcCrits, Part::kNpcCrits, Shown::kPart },
		// A shot's spread reads the condition Gun wear from firing's fire
		// call notes, see Gameplay/Aim/Aim.h. The crosshair shows the spread,
		// so it goes with it. VATS never spreads a shot, so it works alone.
		{ kAccuracy, Part::kAccuracy, Shown::kPart, { kGunWear } },
		{ kCrosshair, Part::kCrosshair, Shown::kPart, { kAccuracy } },
		{ kVatsAccuracy, Part::kVatsAccuracy, Shown::kPart },
		{ kRange, Part::kRange, Shown::kPart },
		// Every shot's jam comes through Gun wear from firing's fire call.
		{ kJamShot, Part::kJam, Shown::kPart, { kGunWear } },
		{ kJamReload, Part::kReloadJam, Shown::kPart, { kJamShot } },
		{ kWornLoot, Part::kSpawn, Shown::kPart },
		{ kConsoleNew, Part::kConsoleNew, Shown::kPart, { kWornLoot } },
		{ kWorldLoot, Part::kWorldLoot, Shown::kPart, { kWornLoot } },
		{ kModlessLoot, Part::kModlessLoot, Shown::kPart, { kWornLoot } },
		{ kGifts, Part::kGifts, Shown::kPart, { kWornLoot } },
		// Food is stamped as it comes through Worn loot's arrival door, see
		// FoodSpoil.h, and the bite, the station rows and the Fertilizer row
		// read those stamps.
		{ kFoodSpoils, Part::kFood, Shown::kPart, { kWornLoot } },
		{ kFoodBite, Part::kFoodBite, Shown::kPart, { kFoodSpoils } },
		// What spoiled food gives, in the menus that show a food's effects.
		// Each place works by itself and shows only what eating gives, see
		// UI/Inventory/ItemCard/Effects.cpp.
		{ kFoodRows, Part::kFoodBite, Shown::kHidden, { kFoodBite }, true },
		// Survival reads the notes eating spoiled food leaves.
		{ kFoodHunger, Part::kFoodHunger, Shown::kPart, { kFoodBite } },
		{ kFoodCook, Part::kFoodCook, Shown::kPart, { kFoodSpoils } },
		{ kFertilizer, Part::kFertilizer, Shown::kPart, { kFoodSpoils } },
		{ kCndContainers, Part::kCardCnd, Shown::kName },
		{ kCndWorkbench, Part::kCardCnd, Shown::kName },
		{ kCndCooking, Part::kCardCnd, Shown::kName },
		// The Pip-Boy builds a card at 2 places, and NEC adds its rows at both
		// or neither, see UI/Inventory/ItemCard/Hooks.cpp.
		{ kCndPipboy, Part::kCardCnd, Shown::kName },
		// The wear rate marks on the Pip-Boy's CND row come from the rates
		// its 2 card places note, see UI/Inventory/ItemCard/Compare.cpp.
		{ kCndPipboyMarks, Part::kCardCnd, Shown::kName, { kCndPipboy } },
		// The 3 card rate places go in together. A card's rate reads the
		// condition noted where the same menu builds its CND row, so each of
		// these card rates is a piece of its own that needs both.
		{ kRateCards, Part::kCardRate, Shown::kHidden, { kFireRate } },
		{ kRateCardsContainers, Part::kCardRate, Shown::kName, { kRateCards, kCndContainers } },
		{ kRateCardsWorkbench, Part::kCardRate, Shown::kName, { kRateCards, kCndWorkbench } },
		{ kRateCardsCooking, Part::kCardRate, Shown::kName, { kRateCards, kCndCooking } },
		{ kRateCardsPipboy, Part::kCardRate, Shown::kName, { kRateCards, kCndPipboy } },
		{ kRateBetter, Part::kCardRate, Shown::kName, { kFireRate } },
		// The sort's note of each stack's condition. The sort's rate and
		// accuracy read it, so it goes in while either goes in, see
		// ItemCard/Rate.cpp.
		{ kSortNote, Part::kSort, Shown::kPart },
		{ kRateSort, Part::kCardRate, Shown::kName, { kFireRate, kSortNote } },
		// The card accuracy and range places, like the card rates, each read
		// the condition noted where the same menu builds its CND row.
		{ kAccuracyCards, Part::kCardAccuracy, Shown::kHidden, { kAccuracy } },
		{ kAccuracyCardsContainers, Part::kCardAccuracy, Shown::kName, { kAccuracyCards, kCndContainers } },
		{ kAccuracyCardsWorkbench, Part::kCardAccuracy, Shown::kName, { kAccuracyCards, kCndWorkbench } },
		{ kAccuracyCardsCooking, Part::kCardAccuracy, Shown::kName, { kAccuracyCards, kCndCooking } },
		{ kAccuracyCardsPipboy, Part::kCardAccuracy, Shown::kName, { kAccuracyCards, kCndPipboy } },
		{ kAccuracySort, Part::kCardAccuracy, Shown::kName, { kAccuracy, kSortNote } },
		{ kRangeCards, Part::kCardRange, Shown::kHidden, { kRange } },
		{ kRangeCardsContainers, Part::kCardRange, Shown::kName, { kRangeCards, kCndContainers } },
		{ kRangeCardsWorkbench, Part::kCardRange, Shown::kName, { kRangeCards, kCndWorkbench } },
		{ kRangeCardsCooking, Part::kCardRange, Shown::kName, { kRangeCards, kCndCooking } },
		{ kRangeCardsPipboy, Part::kCardRange, Shown::kName, { kRangeCards, kCndPipboy } },
		{ kHudBars, Part::kHudBar, Shown::kPart },
		{ kPickupBar, Part::kPickup, Shown::kPart },
		{ kLootMeters, Part::kQuick, Shown::kPart },
		// The list hooks ask whether the bench repairs, see
		// UI/Repair/Workbench/Lists.cpp. The item list's hook marks the
		// rebuild its refresh call changes, so those 2 places are 1 piece.
		// The mod slots and the mod choices each work by themselves.
		{ kBenchItemList, Part::kBenchLists, Shown::kName, { kBench } },
		{ kBenchModLists, Part::kBenchLists, Shown::kName, { kBench }, true },
		// Pip-Boy repairs ride on the bench's places, see
		// UI/Repair/Workbench/Inspect.cpp.
		{ kPipboyRepairs, Part::kPipboyRepairs, Shown::kPart, { kBench } },
		{ kConfirmScroll, Part::kScroll, Shown::kPart },
		{ kTraderRepairs, Part::kTraderRepairs, Shown::kPart },
		// A trader's stock is rolled in their band only while both switches
		// are on, see VendorRepair/Upkeep.cpp.
		{ kStockMerchant, Part::kStock, Shown::kName, { kTraderRepairs, kWornLoot } },
		{ kStockLinked, Part::kStock, Shown::kName, { kTraderRepairs, kWornLoot } },
		{ kInspectPrice, Part::kInspect, Shown::kPart },
		{ kSrm, Part::kSrm, Shown::kPart },
		{ kTips, Part::kTips, Shown::kPart },
		{ kMeleeWear, NO_PART, Shown::kHidden },
		{ kMotorWear, NO_PART, Shown::kHidden },
	});
}();
