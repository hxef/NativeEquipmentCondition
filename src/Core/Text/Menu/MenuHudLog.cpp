#include "Core/Text/Lines.h"

#include "Core/Settings/Settings.h"

// The names and help lines of the HUD settings on the MCM page, see MenuLine
// in Text.h, and the HUD bar sliders' Default sentence. Log detail and Log
// files kept are Hxef Core's rows.
namespace Text
{
	namespace
	{
		constexpr MenuRow ROWS[]{
			{ &Settings::fHudBarX, HUD_BAR_X_NAME, HUD_BAR_X_HELP },
			{ &Settings::fHudBarY, HUD_BAR_Y_NAME, HUD_BAR_Y_HELP },
			{ &Settings::fHudBarLength, HUD_BAR_LENGTH_NAME, HUD_BAR_LENGTH_HELP },
			{ &Settings::fHudBarThickness, HUD_BAR_THICKNESS_NAME, HUD_BAR_THICKNESS_HELP },
			{ &Settings::bHudBarHidesWithCounter, HUD_BAR_HIDES_NAME, HUD_BAR_HIDES_HELP },
			{ &Settings::bHudBarStandsAlone, HUD_BAR_ALONE_NAME, HUD_BAR_ALONE_HELP },
			{ &Settings::bHudBarShowsWord, HUD_BAR_WORD_NAME, HUD_BAR_WORD_HELP },
			{ &Settings::bHudBarFlipped, HUD_BAR_FLIPPED_NAME, HUD_BAR_FLIPPED_HELP },
			{ &Settings::bHudBarPercentOneLine, HUD_BAR_ONE_LINE_NAME, HUD_BAR_ONE_LINE_HELP },
			{ &Settings::fPowerArmorBarX, POWER_ARMOR_BAR_X_NAME, POWER_ARMOR_BAR_X_HELP },
			{ &Settings::fPowerArmorBarY, POWER_ARMOR_BAR_Y_NAME, POWER_ARMOR_BAR_Y_HELP },
			{ &Settings::fPowerArmorBarLength, POWER_ARMOR_BAR_LENGTH_NAME, POWER_ARMOR_BAR_LENGTH_HELP },
			{ &Settings::fPowerArmorBarThickness, POWER_ARMOR_BAR_THICKNESS_NAME, POWER_ARMOR_BAR_THICKNESS_HELP },
			{ &Settings::bPowerArmorBarShowsWord, POWER_ARMOR_BAR_WORD_NAME, POWER_ARMOR_BAR_WORD_HELP },
			{ &Settings::bPowerArmorBarFlipped, POWER_ARMOR_BAR_FLIPPED_NAME, POWER_ARMOR_BAR_FLIPPED_HELP },
			{ &Settings::iPickupCnd, PICKUP_BAR_NAME, PICKUP_BAR_HELP },
			{ &Settings::fPickupBarX, PICKUP_BAR_X_NAME, PICKUP_BAR_X_HELP },
			{ &Settings::fPickupBarY, PICKUP_BAR_Y_NAME, PICKUP_BAR_Y_HELP },
			{ &Settings::fPickupBarLength, PICKUP_BAR_LENGTH_NAME, PICKUP_BAR_LENGTH_HELP },
			{ &Settings::fPickupBarThickness, PICKUP_BAR_THICKNESS_NAME, PICKUP_BAR_THICKNESS_HELP },
			{ &Settings::bPickupBarShowsWord, PICKUP_BAR_WORD_NAME, PICKUP_BAR_WORD_HELP },
			{ &Settings::bPickupBarFlipped, PICKUP_BAR_FLIPPED_NAME, PICKUP_BAR_FLIPPED_HELP },
			{ &Settings::bPickupPenaltyMark, PICKUP_BAR_MARK_NAME, PICKUP_BAR_MARK_HELP },
			{ &Settings::bQuickContainerBarFlipped, QUICK_CONTAINER_BAR_FLIPPED_NAME, QUICK_CONTAINER_BAR_FLIPPED_HELP },
			{ &Settings::bQuickContainerCndAtRight, QUICK_CONTAINER_AT_RIGHT_NAME, QUICK_CONTAINER_AT_RIGHT_HELP },
			{ &Settings::bQuickContainerShowsWord, QUICK_CONTAINER_WORD_NAME, QUICK_CONTAINER_WORD_HELP },
			{ &Settings::fItemCardBarThickness, ITEM_CARD_BAR_THICKNESS_NAME, ITEM_CARD_BAR_THICKNESS_HELP },
			{ &Settings::bItemCardBarFlipped, ITEM_CARD_BAR_FLIPPED_NAME, ITEM_CARD_BAR_FLIPPED_HELP },
			{ &Settings::iApparelFigureCnd, FIGURE_CND_NAME, FIGURE_CND_HELP },
			{ &Settings::fPipboyBarThickness, PIPBOY_BAR_THICKNESS_NAME, PIPBOY_BAR_THICKNESS_HELP },
			{ &Settings::bPipboyBarFlipped, PIPBOY_BAR_FLIPPED_NAME, PIPBOY_BAR_FLIPPED_HELP },
			{ &Settings::bApparelFigureShowsWord, FIGURE_WORD_NAME, FIGURE_WORD_HELP },
			{ &Settings::bRepairOnRenameKey, REPAIR_ON_RENAME_KEY_NAME, REPAIR_ON_RENAME_KEY_HELP },
			{ &Settings::fPenaltyMarkWidth, PENALTY_MARK_WIDTH_NAME, PENALTY_MARK_WIDTH_HELP },
			{ &Settings::bPenaltyMarkAsLine, PENALTY_MARK_LINE_NAME, PENALTY_MARK_LINE_HELP },
			{ &Settings::fTraderSignX, TRADER_SIGN_X_NAME, TRADER_SIGN_X_HELP },
			{ &Settings::fTraderSignY, TRADER_SIGN_Y_NAME, TRADER_SIGN_Y_HELP },
			{ &Settings::iFoodStacks, FOOD_STACKS_NAME, FOOD_STACKS_HELP },
			{ &Settings::bSpoiledFoodFaded, SPOILED_FADED_NAME, SPOILED_FADED_HELP },
		};
	}

	std::span<const MenuRow> MenuHudLog()
	{
		return ROWS;
	}

	std::string MenuHudBarDefault(std::string_view a_help, std::int32_t a_number)
	{
		return Sentences(a_help, Say(HUD_BAR_DEFAULT, a_number), Out::kPage);
	}
}
