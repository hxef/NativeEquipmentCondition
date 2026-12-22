#pragma once

#include "Core/Settings/Settings.h"

#include "hxef/Mcm.h"
#include "hxef/Plugin.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>

// What NEC's files of the folder share: the answers Hxef Core asks for NEC's
// own rows, see Answers.cpp. Private to this folder.
namespace Mcm
{
	// Puts every setting of the UI page back to its default as changes from
	// the page, so they are written and logged as the page's own, in
	// UiPage.cpp. How many changed.
	std::size_t ResetUiPage();

	// Asks the game to work out again what it keeps from a_setting, whose
	// value just changed, by the page or by a pick, a reset or a delete of a
	// preset, which Hxef Core's Preset rows make, in FollowUps.cpp.
	void Followed(const Settings::Named& a_setting);

	// What the game keeps worked out from a setting, done again on the engine's
	// task queue after a change, in FollowUps.cpp.
	enum class FollowUp : std::size_t
	{
		kCards,        // the Pip-Boy's item cards
		kResistances,  // every loaded actor's damage type resistances
		kCarried,      // what the player carries, see SpawnCondition::KeepCarried
		kFood,         // the food the player and companions carry, see FoodSpoil::StampCarried
		kPerks,        // the perk descriptions the Pip-Boy keeps, see CraftingPerks::RetellPipboy
		kFoodCards,    // the Aid cards, for food freshness rows
		kAmmoCards,    // the Ammo cards, for a fusion core's price
		kFoodLines,    // the order and line healths of carried food, see FoodSpoil::SyncCarried
		kTotal,
	};

	void Queue(FollowUp a_followUp);

	// The HUD bar sliders, in HudBar.cpp: the bar's place in HUD units from
	// the screen's top left, from HudCondition::Measured. HudBarValue and
	// HudBarShift answer the 2 slider ids and
	// HudBarDefault their help ids, each nothing for any other id or before
	// that measure. HudBarRanges writes the live ends and value on NEC's
	// entries, true when it wrote one. HudBarPlaced says whether the HUD has
	// measured the bar, so the 2 sliders show.
	[[nodiscard]] bool                        IsHudBar(std::string_view a_id);
	[[nodiscard]] bool                        HudBarPlaced();
	[[nodiscard]] std::optional<double>       HudBarValue(std::string_view a_id);
	[[nodiscard]] std::optional<float>        HudBarShift(std::string_view a_id, float a_number);
	[[nodiscard]] std::optional<std::int32_t> HudBarDefault(std::string_view a_id);
	[[nodiscard]] bool                        HudBarRanges(Scaleform::GFx::Value& a_entries);

}
