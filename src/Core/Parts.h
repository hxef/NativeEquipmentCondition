#pragma once

#include "Core/Settings/Settings.h"

#include "hxef/Parts.h"

#include <cstddef>
#include <cstdint>

// Every part of NEC another mod can take from it, by the name a player reads
// on the MCM page and in NEC.log, in Features.cpp's order, but for food
// spoiling's, which sit with the Gameplay parts though their row comes after
// Worn loot's, which it rides on. Each place NEC
// patches belongs to 1 part: its row's own, see Feature::part, or the one its
// patch call names, see hxef/Patch/Patch.h. Each part has 1 or more pieces, see
// Core/Pieces.h. The names live in Core/Text, 1 table a part, and what each
// setting works through in SETTINGS in Parts.cpp. Both enums sit in namespace
// hxef, where Hxef Core's Parts.h declares them.
namespace hxef
{
	enum class Part : std::uint8_t
	{
		kNone,           // no part, the default of a row that patches nothing
		kPerks,          // Perk repair discount text
		kGunWear,        // Gun wear from firing
		kDamage,         // Worn weapon damage
		kCardDamage,     // Damage shown in menus
		kArmor,          // Worn armor protection
		kCardArmor,      // Protection shown in menus
		kBroken,         // Broken gear rules
		kPrices,         // Worn item prices
		kScrap,          // Less scrap when worn
		kFireRate,       // Slower fire when worn
		kFireSound,      // Slower firing sound
		kCritMeter,      // Fewer criticals when worn
		kNpcCrits,       // Fewer NPC criticals
		kAccuracy,       // Lower accuracy when worn
		kCrosshair,      // Wider crosshair when worn
		kVatsAccuracy,   // Lower VATS hit chance when worn
		kRange,          // Shorter range when worn
		kJam,            // Jamming
		kReloadJam,      // Single shot gun jams
		kFood,           // Food spoils
		kFoodBite,       // Eating spoiled food
		kFoodHunger,     // Spoiled food in Survival
		kFoodCook,       // Spoiled food kept out of recipes
		kFertilizer,     // Fertilizer from spoiled food
		kSpawn,          // Worn loot
		kConsoleNew,     // Console items arrive new
		kWorldLoot,      // Loot outside containers
		kModlessLoot,    // Loot with no mod slots
		kGifts,          // Quest rewards arrive new
		kCardCnd,        // CND on item cards
		kCardRate,       // Fire rate shown in menus
		kCardAccuracy,   // Accuracy shown in menus
		kCardRange,      // Range shown in menus
		kSort,           // Inventory sorting
		kHudBar,         // HUD condition bars
		kPickup,         // Pickup CND bar
		kQuick,          // Quick container meters
		kBench,          // Workbench repairs
		kBenchLists,     // Worn items in workbench lists
		kPipboyRepairs,  // Pip-Boy repairs
		kScroll,         // Scrolling component lists
		kTraderRepairs,  // Trader repairs
		kStock,          // Trader stock condition
		kInspect,        // Inspect price fix
		kSrm,            // Console repair (srm)
		kTips,           // Loading screen tips
		// From here on, places no mod takes anything from, each named after its
		// row's part.
		kTrace,            // a place that only feeds the trace logs
		kBenchMessages,    // the bench place that also shows NEC's 2 messages when MODIFY opens nothing
		kTraderKeys,       // the barter place that keeps REPAIR's key out of other buttons' combinations
		kFertilizerNeeds,  // the chemistry station place that shows what NEC's Fertilizer row needs
		kTraderSignBack,   // the barter place that lets the trader repair sign take the list's background, and its own colour when moved
		kFoodTakeOrder,    // the container place that has a take or store of food move the stack its line shows
		kTotal,
	};

}

// No part, the default of a row that patches nothing, from hxef/Parts.h.

using hxef::NO_PART;
using hxef::Part;

inline constexpr std::size_t PART_COUNT = static_cast<std::size_t>(Part::kTotal);

// The 3 name files of Core/Text split the parts here: the Condition and
// Gameplay rows from kPerks to kFertilizer, the Worn loot rows from kSpawn to
// kGifts, the UI rows from kCardCnd to kTips.
static_assert(static_cast<int>(Part::kFertilizer) + 1 == static_cast<int>(Part::kSpawn));
static_assert(static_cast<int>(Part::kGifts) + 1 == static_cast<int>(Part::kCardCnd));
static_assert(static_cast<int>(Part::kTips) + 1 == static_cast<int>(Part::kTrace));

namespace hxef
{
	enum class Piece : std::uint8_t;  // Core/Pieces.h
}
using hxef::Piece;
