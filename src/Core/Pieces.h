#pragma once

#include "Core/Parts.h"

#include <cstddef>
#include <cstdint>

// The pieces of every part: the smallest thing a player could notice being
// off by itself. Places nobody could tell apart in play are 1 piece, and a
// place can be 1 piece, 2 or none. The MCM page and NEC.log name each piece
// that is off, "CND on item cards (containers and traders): off, left to
// A.dll." A piece is off when a place of it is off, or when a piece it needs
// is off. PLACES in Places.cpp says which place is which piece, PieceRows.h
// what each piece needs and its part, and the names live in Core/Text.
namespace hxef
{
	enum class Piece : std::uint8_t
	{
		kNone,
		// Workbench repairs, first since the perk text needs it, and its small
		// places, which no player could tell apart
		kBench,
		kBenchDetails,
		// Perk repair discount text
		kPerksChart,
		kPerksPipboy,
		// Gun wear from firing
		kGunWear,
		// Worn weapon damage
		kDmgMeleePhysical,
		kDmgMeleeEnergy,
		kDmgGunPhysical,
		kDmgGunEnergy,
		kDmgBlastPhysical,
		kDmgBlastEnergy,
		kDmgBlastObjects,
		kDmgHitEffects,
		kDmgBlastEffects,
		// Damage shown in menus
		kCardDmgPhysical,
		kCardDmgEnergy,
		kCardDmgModEffects,
		kCardDmgOwnEffects,
		kCardDmgBlast,
		// Worn armor protection
		kArmorDr,
		kArmorEnergyRad,
		kArmorBestMark,
		kArmorNpcRanking,
		// Protection shown in menus
		kCardArmorMenus,
		kCardArmorCompare,
		kCardArmorPipboy,
		kCardArmorDoll,
		// Broken gear rules
		kBrokenTakeOff,
		kBrokenPutBack,
		// Worn item prices
		kPrices,
		// Less scrap when worn
		kScrapBench,
		kScrapWorkshop,
		// Slower fire when worn
		kFireRate,
		kFireRateNpcGuns,
		// Slower firing sound
		kFireSound,
		// Fewer criticals when worn, Fewer NPC criticals
		kCritMeter,
		kNpcCrits,
		// Lower accuracy when worn, Wider crosshair when worn, Lower VATS hit
		// chance when worn, Shorter range when worn
		kAccuracy,
		kCrosshair,
		kVatsAccuracy,
		kRange,
		// Jamming, Single shot gun jams
		kJamShot,
		kJamReload,
		// Worn loot, its 2 exceptions and its 2 side parts
		kWornLoot,
		kConsoleNew,
		kWorldLoot,
		kModlessLoot,
		kGifts,
		// Food spoils, which rides on Worn loot's arrival door, and its 3 groups
		kFoodSpoils,
		kFoodBite,
		kFoodRows,
		kFoodHunger,
		kFoodCook,
		kFertilizer,
		// CND on item cards
		kCndContainers,
		kCndWorkbench,
		kCndCooking,
		kCndPipboy,
		kCndPipboyMarks,
		// Fire rate shown in menus
		kRateCards,
		kRateCardsContainers,
		kRateCardsWorkbench,
		kRateCardsCooking,
		kRateCardsPipboy,
		kRateBetter,
		// Inventory sorting, above the sorts that need it
		kSortNote,
		// Fire rate shown in menus again
		kRateSort,
		// Accuracy shown in menus
		kAccuracyCards,
		kAccuracyCardsContainers,
		kAccuracyCardsWorkbench,
		kAccuracyCardsCooking,
		kAccuracyCardsPipboy,
		kAccuracySort,
		// Range shown in menus
		kRangeCards,
		kRangeCardsContainers,
		kRangeCardsWorkbench,
		kRangeCardsCooking,
		kRangeCardsPipboy,
		// The rest of the parts from HUD condition bars to Loading screen tips,
		// each 1 piece but Worn items in workbench lists and Trader stock
		// condition, which have 2 each
		kHudBars,
		kPickupBar,
		kLootMeters,
		kBenchItemList,
		kBenchModLists,
		kPipboyRepairs,
		kConfirmScroll,
		kTraderRepairs,
		kStockMerchant,
		kStockLinked,
		kInspectPrice,
		kSrm,
		kTips,
		// Wear from melee hits and bashes, and from a motor blade's cuts, which
		// no mod can take
		kMeleeWear,
		kMotorWear,
		kTotal,
	};
}

using hxef::Piece;

inline constexpr std::size_t PIECE_COUNT = static_cast<std::size_t>(Piece::kTotal);
