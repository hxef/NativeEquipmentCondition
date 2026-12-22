#pragma once

// The settings under [Balance]: the numbers that tune each feature, and the 1
// switch that sets how the supplies join a repair's components. Included by
// Settings.h only, after Live and the settings NEC.ini has before them.
// Private to this folder. A number that counts as a range carries its ends
// here and is read with Held() where a rule uses it: a value past an end
// counts as that end, while the Settings line still prints it as typed. Keep
// those ends in step with its slider in config.json. An end left out is
// open, so a number past the slider on that side counts in full. GetValue()
// alone holds no number.
namespace Settings
{
	// Balance. Each tunes a feature and is read where it is used. A floor at
	// 1, or a jam chance of 0, leaves the result vanilla, so such a feature
	// has no switch.

	// What the wear rate of the player's weapons is multiplied by, see
	// WeaponWear/Rate.cpp. Counts from 0, NaN as 0, since below 0 a gun would
	// gain condition as it fires.
	inline Live<float> fWearRateMult{ "Balance", "fWearRateMult", 1.0F, { .low = 0.0F, .nan = 0.0F } };

	// The same for every NPC's weapons, in place of fWearRateMult.
	inline Live<float> fNpcWearRateMult{ "Balance", "fNpcWearRateMult", 0.33F, { .low = 0.0F, .nan = 0.0F } };

	// What the wear an automatic weapon takes as it fires or cuts is
	// multiplied by, on top of either of those, see WeaponWear/Rate.cpp.
	// Counts as 0 to 10, NaN as 0.
	inline Live<float> fAutoWearRateMult{ "Balance", "fAutoWearRateMult", 1.0F, { .low = 0.0F, .high = 10.0F, .nan = 0.0F } };

	// What the wear a weapon with a suppressor takes as it fires is
	// multiplied by, from 0.5 to 2, on top of the others, see
	// WeaponWear/Rate.cpp. NaN counts as 0.5.
	inline Live<float> fSuppressedWearRateMult{ "Balance", "fSuppressedWearRateMult", 1.0F, { .low = 0.5F, .high = 2.0F, .nan = 0.5F } };

	// What the wear rate of the player's armor is multiplied by, see
	// ArmorWear/Rate.cpp. Counts from 0, NaN as 0, since below 0 a piece
	// would gain condition from every blow.
	inline Live<float> fArmorWearRateMult{ "Balance", "fArmorWearRateMult", 1.0F, { .low = 0.0F, .nan = 0.0F } };

	// The same for every NPC's armor, in place of fArmorWearRateMult.
	inline Live<float> fNpcArmorWearRateMult{ "Balance", "fNpcArmorWearRateMult", 1.0F, { .low = 0.0F, .nan = 0.0F } };

	// What a companion's weapon wear is multiplied by, up to 1, on top of
	// fNpcWearRateMult, see Condition/Crew.h. Counts as 0 to 1.
	inline Live<float> fCompanionWearRateMult{ "Balance", "fCompanionWearRateMult", 1.0F, { .low = 0.0F, .high = 1.0F } };

	// The same for the weapons of a settler of a settlement the player owns.
	inline Live<float> fSettlerWearRateMult{ "Balance", "fSettlerWearRateMult", 1.0F, { .low = 0.0F, .high = 1.0F } };

	// What a companion's armor and clothing wear is multiplied by, up to 1, on
	// top of fNpcArmorWearRateMult. Counts as 0 to 1.
	inline Live<float> fCompanionArmorWearRateMult{ "Balance", "fCompanionArmorWearRateMult", 1.0F, { .low = 0.0F, .high = 1.0F } };

	// The same for a settler's armor and clothing.
	inline Live<float> fSettlerArmorWearRateMult{ "Balance", "fSettlerArmorWearRateMult", 1.0F, { .low = 0.0F, .high = 1.0F } };

	// What a weapon at nothing still hits for, as a share of its full damage,
	// see HealthDamage/Curve.h. Counts as 0 to 1, NaN as 0, since above 1 a
	// worn gun would do more damage than a new one.
	inline Live<float> fDamageFloor{ "Balance", "fDamageFloor", 0.66F, { .low = 0.0F, .high = 1.0F, .nan = 0.0F } };

	// The condition where wear starts to cost a weapon its damage, fire rate,
	// criticals, accuracy and range, see Condition::Share. Counts as 0 to 1,
	// NaN as 1.
	inline Live<float> fWeaponPenaltyStart{ "Balance", "fWeaponPenaltyStart", 1.0F, { .low = 0.0F, .high = 1.0F, .nan = 1.0F } };

	// What a piece of armor at nothing still protects for, as a share of its
	// full resistances, see ArmorRating.h. Counts as 0 to 1, NaN as 0, since
	// below 0 a worn piece would take resistance away from the other pieces.
	inline Live<float> fArmorFloor{ "Balance", "fArmorFloor", 0.66F, { .low = 0.0F, .high = 1.0F, .nan = 0.0F } };

	// The condition where wear starts to cost a piece of armor its
	// protection, see Condition::Share. Counts as 0 to 1, NaN as 1.
	inline Live<float> fArmorPenaltyStart{ "Balance", "fArmorPenaltyStart", 1.0F, { .low = 0.0F, .high = 1.0F, .nan = 1.0F } };

	// What a worn item is worth, as its condition raised to this power, see
	// ItemValue.cpp. Counts from 0, NaN as 0, since below 0 a worn item would
	// sell for more than a new one and a broken one for minus 2 billion caps.
	inline Live<float> fValueExponent{ "Balance", "fValueExponent", 1.5F, { .low = 0.0F, .nan = 0.0F } };

	// Whether a fusion core's price follows its charge, and a power armor
	// piece's its condition, by fValueExponent's curve. When off, that kind
	// keeps the full price, see ItemValue.cpp. No preset holds them, see
	// NOT_HELD in main.cpp.
	inline Live<bool> bFusionCorePricesFollowCharge{ "Balance", "bFusionCorePricesFollowCharge", true };
	inline Live<bool> bPowerArmorPricesFollowCondition{ "Balance", "bPowerArmorPricesFollowCondition", true };

	// How fast an automatic weapon at nothing fires, as a share of its own
	// rate, see FireRate.cpp. Counts as 0.1 to 1, NaN as 0.1.
	inline Live<float> fFireRateFloor{ "Balance", "fFireRateFloor", 0.75F, { .low = 0.1F, .high = 1.0F, .nan = 0.1F } };

	// How much of the VATS critical meter a shot from a weapon at nothing
	// fills, and how much of its critical chance an NPC's weapon at nothing
	// keeps, see CritMeter.cpp.
	inline Live<float> fCritMeterFloor{ "Balance", "fCritMeterFloor", 0.5F };

	// How accurate a gun at nothing still is, as a share of its accuracy, see
	// Gameplay/Aim/Accuracy.cpp. Counts as 0.1 to 1, NaN as 0.1.
	inline Live<float> fAccuracyFloor{ "Balance", "fAccuracyFloor", 0.75F, { .low = 0.1F, .high = 1.0F, .nan = 0.1F } };

	// How far a gun at nothing still carries its damage, as a share of its
	// range, see Gameplay/Aim/Range.cpp. Counts as 0 to 1, NaN as 0. At 0 a
	// broken gun hits at its out of range share at any distance.
	inline Live<float> fRangeFloor{ "Balance", "fRangeFloor", 0.75F, { .low = 0.0F, .high = 1.0F, .nan = 0.0F } };

	// How often the player's gun at nothing jams, as a chance per magazine,
	// see Jam.h. Counts as 0 to 1, NaN as 0, and 0 turns jams off.
	inline Live<float> fJamChance{ "Balance", "fJamChance", 1.0F, { .low = 0.0F, .high = 1.0F, .nan = 0.0F } };

	// The condition below which the player's guns can jam, see Jam.h. Counts
	// as 0 to 1, NaN as 0, and 0 turns jams off.
	inline Live<float> fJamStart{ "Balance", "fJamStart", 0.5F, { .low = 0.0F, .high = 1.0F, .nan = 0.0F } };

	// What a repair at a workbench costs, against the mod as tuned, see
	// Workbench/Cost.h. Counts as 0 to 10, NaN as 0. The order lays a bill
	// out one unit at a time, so a multiple in the millions would run the
	// game out of memory.
	inline Live<float> fBenchCostMult{ "Balance", "fBenchCostMult", 1.0F, { .low = 0.0F, .high = 10.0F, .nan = 0.0F } };

	// What the last rank of a crafting perk takes off a workbench repair's
	// components, a whole percent, 0 to 99, see CraftingPerks.h. Never 100:
	// a multiple of 0 would make a paid repair that takes no components.
	inline Live<std::int32_t> iPerkComponentDiscount{ "Balance", "iPerkComponentDiscount", 50, { .low = 0, .high = 99 } };

	// What a spare is worth, against what vanilla scrapping gives it at 0.5,
	// see Workbench/Spares.h. Counts as 0.5 to 2, NaN as 0.5.
	inline Live<float> fSpareWorthMult{ "Balance", "fSpareWorthMult", 1.0F, { .low = 0.5F, .high = 2.0F, .nan = 0.5F } };

	// The least condition a spare restores, a percent in steps of 0.1, see
	// LeastTenths in Workbench/Spares.h. Counts as 0.1 to 20, NaN as 0.1.
	inline Live<float> fSpareMinimum{ "Balance", "fSpareMinimum", 2.0F, { .low = 0.1F, .high = 20.0F, .nan = 0.1F } };

	// The condition from which a workbench mends an item for nothing, a
	// percent in steps of 0.5, compared with an item's condition to the tenth,
	// see Repair::CardTenthsFrom and Workbench/Bench.h.
	inline Live<float> fFreeMendFrom{ "Balance", "fFreeMendFrom", 97.5F };

	// How many of each supply a paid workbench repair takes, 0 to 5, see
	// Workbench/Supplies.h. 0 turns them off.
	inline Live<std::int32_t> iRepairSupplies{ "Balance", "iRepairSupplies", 1, { .low = 0, .high = 5 } };

	// Whether a supply the item's components already take counts toward them,
	// so the repair takes the larger of the 2 counts. When off, it takes both
	// added up, see Workbench/Supplies.h.
	inline Live<bool> bSuppliesCountAsComponents{ "Balance", "bSuppliesCountAsComponents", true };

	// The condition from which a workbench repair takes only its supplies, a
	// percent in steps of 0.5, counted as fFreeMendFrom is, see
	// Workbench/Supplies.h.
	inline Live<float> fSuppliesOnlyFrom{ "Balance", "fSuppliesOnlyFrom", 87.5F };

	// The condition from which a workbench opens mod slots, a whole percent,
	// see Workbench/Bench.h. Counts as 0 to 100.
	inline Live<std::int32_t> iModdingFrom{ "Balance", "iModdingFrom", 100, { .low = 0, .high = 100 } };

	// The condition a workbench repair that takes components can start from
	// with every rank of its crafting perk short, a whole percent, see
	// Workbench/Lock.h. Each rank short is an equal share of it. Counts as 0
	// to 100.
	inline Live<std::int32_t> iPerkLock{ "Balance", "iPerkLock", 100, { .low = 0, .high = 100 } };

	// What a trader asks for a repair, against the mod as tuned, see
	// VendorRepair/Quote.h. Counts up to 10: a multiple in the millions
	// overflows the price rounding and would sell steps for 1 cap.
	inline Live<float> fTraderPriceMult{ "Balance", "fTraderPriceMult", 1.0F, { .high = 10.0F } };

	// A kind of gear under its share of a trader's stock is repaired 10%
	// lower, and 10% lower again for every this many percent more of other
	// goods, see VendorRepair/Stock.h. Counts as 0 to 20, and 0 stops the
	// repair at once.
	inline Live<std::int32_t> iTraderLeeway{ "Balance", "iTraderLeeway", 8, { .low = 0, .high = 20 } };

	// How many rows of a kind a trader must restock to repair it to full,
	// weapons 2 more, see VendorRepair/Stock.h. Counts as 10 to 30.
	inline Live<std::int32_t> iTraderFullStock{ "Balance", "iTraderFullStock", 16, { .low = 10, .high = 30 } };

	// How many game days raw food and crops keep before they spoil, see
	// FoodSpoil.h. Counts as 0.25 to 30, NaN as 2.
	inline Live<float> fRawFoodDays{ "Balance", "fRawFoodDays", 2.0F, { .low = 0.25F, .high = 30.0F, .nan = 2.0F } };

	// The same for cooked food, NaN as 7.
	inline Live<float> fCookedFoodDays{ "Balance", "fCookedFoodDays", 7.0F, { .low = 0.25F, .high = 30.0F, .nan = 7.0F } };

	// How fast food spoils in a fridge or a cooler, 1 for as fast as
	// anywhere. Counts as 0.01 to 1, never 0, so a store always has a day to
	// write and a take always reads it back.
	inline Live<float> fFridgeSpoilSpeed{ "Balance", "fFridgeSpoilSpeed", 0.5F, { .low = 0.01F, .high = 1.0F } };

	// How much spoiled food a chemistry station takes for 1 Fertilizer, see
	// Fertilizer.cpp. Counts as 0 to 20, and 0 removes the Fertilizer row.
	inline Live<std::int32_t> iSpoiledPerFertilizer{ "Balance", "iSpoiledPerFertilizer", 10, { .low = 0, .high = 20 } };

	// The healing and bonuses spoiled food gives outside Survival, in % of the
	// fresh food's, see FoodSpoil/Eat.cpp. Counts as 0 to 100. In Survival it
	// gives none.
	inline Live<std::int32_t> iSpoiledHealing{ "Balance", "iSpoiledHealing", 10, { .low = 0, .high = 100 } };

	// The hunger and thirst spoiled food fills in Survival, in % of the fresh
	// food's, see FoodSpoil/Hunger.cpp. Counts as 0 to 100.
	inline Live<std::int32_t> iSpoiledHunger{ "Balance", "iSpoiledHunger", 10, { .low = 0, .high = 100 } };

	// How many extra rads spoiled food gives, see FoodSpoil/Rads.cpp. Counts
	// as 0 to 5, and 1 gives 15 for raw food and 5 for the rest.
	inline Live<float> fSpoiledRadsMult{ "Balance", "fSpoiledRadsMult", 1.0F, { .low = 0.0F, .high = 5.0F } };

	// How many times the fresh food's chance of making the player sick
	// spoiled food has in Survival, see FoodSpoil/Sickness.cpp. Counts as 1
	// to 20. Food with no chance of its own takes the smallest any food has.
	inline Live<std::int32_t> iSpoiledSicknessMult{ "Balance", "iSpoiledSicknessMult", 5, { .low = 1, .high = 20 } };
}
