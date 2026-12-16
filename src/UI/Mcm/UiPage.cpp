#include "UI/Mcm/Bridge.h"

#include "Core/Settings/Settings.h"

#include "hxef/Settings.h"

#include <cstddef>

// The settings of MCM's UI page, which Reset UI settings puts back to their
// defaults, see Buttons.cpp. None is held by a preset, so each default is
// NEC.ini's value, and the line of each setting it changes goes from
// NEC_custom.ini.
namespace Mcm
{
	namespace
	{
		using hxef::Settings::Setting;

		// Every row of the UI page that sets something, in config.json's
		// order. A row added to the page goes here too, or the reset skips it.
		const Setting UI_PAGE[]{
			&Settings::iWeaponCnd,
			&Settings::fHudBarX,
			&Settings::fHudBarY,
			&Settings::fHudBarLength,
			&Settings::fHudBarThickness,
			&Settings::bHudBarShowsWord,
			&Settings::bHudBarFlipped,
			&Settings::bHudBarPercentOneLine,
			&Settings::bHudBarHidesWithCounter,
			&Settings::bHudBarStandsAlone,
			&Settings::iPowerArmorCnd,
			&Settings::fPowerArmorBarX,
			&Settings::fPowerArmorBarY,
			&Settings::fPowerArmorBarLength,
			&Settings::fPowerArmorBarThickness,
			&Settings::bPowerArmorBarShowsWord,
			&Settings::bPowerArmorBarFlipped,
			&Settings::iPickupCnd,
			&Settings::fPickupBarX,
			&Settings::fPickupBarY,
			&Settings::fPickupBarLength,
			&Settings::fPickupBarThickness,
			&Settings::bPickupBarShowsWord,
			&Settings::bPickupBarFlipped,
			&Settings::bPickupPenaltyMark,
			&Settings::iQuickContainerCnd,
			&Settings::bQuickContainerBarFlipped,
			&Settings::bQuickContainerCndAtRight,
			&Settings::bQuickContainerShowsWord,
			&Settings::iItemCardCnd,
			&Settings::fItemCardBarThickness,
			&Settings::bItemCardBarFlipped,
			&Settings::bCardWearRate,
			&Settings::bPowerArmorCardCnd,
			&Settings::iCndDecimals,
			&Settings::bCndColumn,
			&Settings::iApparelFigureCnd,
			&Settings::fPipboyBarThickness,
			&Settings::bPipboyBarFlipped,
			&Settings::bApparelFigureShowsWord,
			&Settings::bRepairOnRenameKey,
			&Settings::fPenaltyMarkWidth,
			&Settings::bPenaltyMarkAsLine,
			&Settings::iFoodStacks,
			&Settings::bSpoiledFoodFaded,
			&Settings::bFridgeIcon,
		};
	}

	// Each setting back as a change from the page, so it is written and
	// logged as one. A switch or stepper left to another mod stays off, as
	// the page leaves it.
	std::size_t ResetUiPage()
	{
		return hxef::Settings::ResetToDefaults(UI_PAGE, true);
	}
}
