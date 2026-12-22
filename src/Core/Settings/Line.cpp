#include "Core/Settings/Settings.h"

#include <span>

// Every switch and number in NEC.ini's order, the 1 list Hxef Core reads them
// from for the Settings line, the MCM page, the presets and the Papyrus API,
// and the switches and steppers the rows of Features.cpp turn on with.
namespace Settings
{
	namespace
	{
		// The switches and CND steppers a row of Features.cpp turns on with.
		// Every one is here, so the walks of what is left to other mods find
		// it.
		constexpr Gate GATES[]{
			&bSpawnCondition,
			&bWorkbenchRepair,
			&bVendorRepair,
			&bLoadingTips,
			&iWeaponCnd,
			&iQuickContainerCnd,
			&bConfirmScroll,
			&bInspectPrice,
			&bFoodSpoils,
		};

		// Every switch and number in NEC.ini's order: [Features], [Loot],
		// [Balance], [HUD], then the 2 of [Log] Hxef Core makes and NEC's
		// page shows. The Settings line says each section as it starts, and
		// [Log] and [Presets] at its end, see hxef::Settings::LineFrom.
		constexpr hxef::Settings::Setting EVERY_SETTING[]{
			&bNecOn,
			&bPlainApparelNeverWears,
			&bSpawnCondition,
			&bWorkbenchRepair,
			&bVendorRepair,
			&bTraderSign,
			&bSpareRepair,
			&iPipboyRepair,
			&iUnscrappableSpares,
			&iKeepSpareMods,
			&iSpareModRows,
			&iRepairBoxRow,
			&iRepairLock,
			&bLockSpares,
			&bRepairBoxColumns,
			&bRepairBoxGains,
			&bLoadingTips,
			&iWeaponCnd,
			&iPowerArmorCnd,
			&iQuickContainerCnd,
			&iItemCardCnd,
			&bCardWearRate,
			&bPowerArmorCardCnd,
			&iCndDecimals,
			&bCndColumn,
			&bConfirmScroll,
			&bInspectPrice,
			&bFoodSpoils,
			&bFridgeIcon,
			&iLootShift,
			&iLootSurpriseOdds,
			&fLootAreaEffect,
			&fWearRateMult,
			&fNpcWearRateMult,
			&fAutoWearRateMult,
			&fArmorWearRateMult,
			&fNpcArmorWearRateMult,
			&fCompanionWearRateMult,
			&fSettlerWearRateMult,
			&fCompanionArmorWearRateMult,
			&fSettlerArmorWearRateMult,
			&fSuppressedWearRateMult,
			&fDamageFloor,
			&fWeaponPenaltyStart,
			&fArmorFloor,
			&fArmorPenaltyStart,
			&fValueExponent,
			&bFusionCorePricesFollowCharge,
			&bPowerArmorPricesFollowCondition,
			&fFireRateFloor,
			&fCritMeterFloor,
			&fAccuracyFloor,
			&fRangeFloor,
			&fJamChance,
			&fJamStart,
			&fBenchCostMult,
			&iPerkComponentDiscount,
			&fSpareWorthMult,
			&fSpareMinimum,
			&fFreeMendFrom,
			&iRepairSupplies,
			&bSuppliesCountAsComponents,
			&fSuppliesOnlyFrom,
			&iModdingFrom,
			&iPerkLock,
			&fTraderPriceMult,
			&iTraderLeeway,
			&iTraderFullStock,
			&fRawFoodDays,
			&fCookedFoodDays,
			&fFridgeSpoilSpeed,
			&iSpoiledPerFertilizer,
			&iSpoiledHealing,
			&iSpoiledHunger,
			&fSpoiledRadsMult,
			&iSpoiledSicknessMult,
			&fHudBarX,
			&fHudBarY,
			&fHudBarLength,
			&fHudBarThickness,
			&bHudBarHidesWithCounter,
			&bHudBarStandsAlone,
			&bHudBarShowsWord,
			&bHudBarFlipped,
			&bHudBarPercentOneLine,
			&fPowerArmorBarX,
			&fPowerArmorBarY,
			&fPowerArmorBarLength,
			&fPowerArmorBarThickness,
			&bPowerArmorBarShowsWord,
			&bPowerArmorBarFlipped,
			&iPickupCnd,
			&fPickupBarX,
			&fPickupBarY,
			&fPickupBarLength,
			&fPickupBarThickness,
			&bPickupBarShowsWord,
			&bPickupBarFlipped,
			&bPickupPenaltyMark,
			&bQuickContainerBarFlipped,
			&bQuickContainerCndAtRight,
			&bQuickContainerShowsWord,
			&fItemCardBarThickness,
			&bItemCardBarFlipped,
			&iApparelFigureCnd,
			&fPipboyBarThickness,
			&bPipboyBarFlipped,
			&bApparelFigureShowsWord,
			&bRepairOnRenameKey,
			&fPenaltyMarkWidth,
			&bPenaltyMarkAsLine,
			&fTraderSignX,
			&fTraderSignY,
			&iFoodStacks,
			&bSpoiledFoodFaded,
			&bTraceLogs,
			&iLogFiles,
		};
	}

	std::span<const Gate> Gates()
	{
		return GATES;
	}

	std::span<const hxef::Settings::Setting> EverySetting()
	{
		return EVERY_SETTING;
	}
}
