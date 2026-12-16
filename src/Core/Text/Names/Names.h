#pragma once

#include "Core/Text/Lines.h"

#include "Core/Parts.h"
#include "Core/Pieces.h"

#include "hxef/Parts.h"

#include <array>
#include <cstddef>
#include <optional>
#include <span>

// The names of every part and piece, and the phrases a setting's sentence
// says, see Core/Parts.h and Core/Pieces.h, each table in the enum's order.
// Names.cpp hands them to Hxef Core, which names the parts and pieces on the
// MCM page and in NEC.log. Core/Pieces.cpp checks that every piece shown by a name of its
// own has 1 name here. Private to Core/Text and to that check.
namespace Text
{
	// The names of the parts of the Condition and Gameplay rows.
	inline constexpr PartRow PLAY_PARTS[]{
		{ Part::kPerks, PART_PERKS },
		{ Part::kGunWear, PART_GUN_WEAR },
		{ Part::kDamage, PART_DAMAGE },
		{ Part::kCardDamage, PART_CARD_DAMAGE },
		{ Part::kArmor, PART_ARMOR },
		{ Part::kCardArmor, PART_CARD_ARMOR },
		{ Part::kBroken, PART_BROKEN },
		{ Part::kPrices, PART_PRICES },
		{ Part::kScrap, PART_SCRAP },
		{ Part::kFireRate, PART_FIRE_RATE },
		{ Part::kFireSound, PART_FIRE_SOUND },
		{ Part::kCritMeter, PART_CRIT_METER },
		{ Part::kNpcCrits, PART_NPC_CRITS },
		{ Part::kAccuracy, PART_ACCURACY },
		{ Part::kCrosshair, PART_CROSSHAIR },
		{ Part::kVatsAccuracy, PART_VATS_ACCURACY },
		{ Part::kRange, PART_RANGE },
		{ Part::kJam, PART_JAM },
		{ Part::kReloadJam, PART_RELOAD_JAM },
		{ Part::kFood, PART_FOOD },
		{ Part::kFoodBite, PART_FOOD_BITE },
		{ Part::kFoodHunger, PART_FOOD_HUNGER },
		{ Part::kFoodCook, PART_FOOD_COOK },
		{ Part::kFertilizer, PART_FERTILIZER },
	};

	// The names of the Worn loot parts, from Worn loot to Quest rewards arrive
	// new.
	inline constexpr PartRow LOOT_PARTS[]{
		{ Part::kSpawn, PART_SPAWN },
		{ Part::kConsoleNew, PART_CONSOLE_NEW },
		{ Part::kWorldLoot, PART_WORLD_LOOT },
		{ Part::kModlessLoot, PART_MODLESS_LOOT },
		{ Part::kGifts, PART_GIFTS },
	};

	// The names of the parts of the UI rows.
	inline constexpr PartRow UI_PARTS[]{
		{ Part::kCardCnd, PART_CARD_CND },
		{ Part::kCardRate, PART_CARD_RATE },
		{ Part::kCardAccuracy, PART_CARD_ACCURACY },
		{ Part::kCardRange, PART_CARD_RANGE },
		{ Part::kSort, PART_SORT },
		{ Part::kHudBar, PART_HUD_BAR },
		{ Part::kPickup, PART_PICKUP_BAR },
		{ Part::kQuick, PART_QUICK },
		{ Part::kBench, PART_BENCH },
		{ Part::kBenchLists, PART_BENCH_LISTS },
		{ Part::kPipboyRepairs, PART_PIPBOY_REPAIRS },
		{ Part::kScroll, PART_SCROLL },
		{ Part::kTraderRepairs, PART_TRADER_REPAIRS },
		{ Part::kStock, PART_STOCK },
		{ Part::kInspect, PART_INSPECT },
		{ Part::kSrm, PART_SRM },
		{ Part::kTips, PART_TIPS },
	};

	// The names of the pieces of the Condition and Gameplay parts from Perk
	// repair discount text to Damage shown in menus, and of Less scrap when
	// worn. The Pip-Boy of Perk repair discount text is in UI_PIECES.
	inline constexpr PieceWords PLAY_PIECES[]{
		{ Piece::kPerksChart, PIECE_PERK_CHART },
		{ Piece::kDmgMeleePhysical, PIECE_MELEE_PHYSICAL },
		{ Piece::kDmgMeleeEnergy, PIECE_MELEE_ENERGY },
		{ Piece::kDmgGunPhysical, PIECE_GUN_PHYSICAL },
		{ Piece::kDmgGunEnergy, PIECE_GUN_ENERGY },
		{ Piece::kDmgBlastPhysical, PIECE_BLAST_PHYSICAL },
		{ Piece::kDmgBlastEnergy, PIECE_BLAST_ENERGY },
		{ Piece::kDmgBlastObjects, PIECE_BLAST_OBJECTS },
		{ Piece::kDmgHitEffects, PIECE_HIT_EFFECTS },
		{ Piece::kDmgBlastEffects, PIECE_BLAST_EFFECTS },
		{ Piece::kCardDmgPhysical, PIECE_CARD_PHYSICAL },
		{ Piece::kCardDmgEnergy, PIECE_CARD_ENERGY },
		{ Piece::kCardDmgModEffects, PIECE_CARD_MOD_EFFECTS },
		{ Piece::kCardDmgOwnEffects, PIECE_CARD_OWN_EFFECTS },
		{ Piece::kCardDmgBlast, PIECE_BLAST },
		{ Piece::kScrapBench, PIECE_SCRAP_BENCH },
		{ Piece::kScrapWorkshop, PIECE_SCRAP_WORKSHOP },
	};

	// The names of the pieces of Worn armor protection, Protection shown in
	// menus and Broken gear rules.
	inline constexpr PieceWords ARMOR_PIECES[]{
		{ Piece::kArmorDr, PIECE_ARMOR_DR },
		{ Piece::kArmorEnergyRad, PIECE_ARMOR_ENERGY_RAD },
		{ Piece::kArmorBestMark, PIECE_ARMOR_BEST_MARK },
		{ Piece::kArmorNpcRanking, PIECE_ARMOR_NPC_RANKING },
		{ Piece::kCardArmorMenus, PIECE_CARD_ARMOR_MENUS },
		{ Piece::kCardArmorCompare, PIECE_CARD_ARMOR_COMPARE },
		{ Piece::kCardArmorPipboy, PIECE_CARD_ARMOR_PIPBOY },
		{ Piece::kCardArmorDoll, PIECE_CARD_ARMOR_DOLL },
		{ Piece::kBrokenTakeOff, PIECE_TAKE_OFF },
		{ Piece::kBrokenPutBack, PIECE_PUT_BACK },
	};

	// The names of the pieces of the UI parts. The menus of CND on item cards
	// name the same menus' pieces of Fire rate shown in menus, Accuracy shown
	// in menus and Range shown in menus.
	inline constexpr PieceWords UI_PIECES[]{
		{ Piece::kPerksPipboy, PIECE_PIPBOY },
		{ Piece::kCndContainers, PIECE_CONTAINERS },
		{ Piece::kCndWorkbench, PIECE_WORKBENCHES },
		{ Piece::kCndCooking, PIECE_COOKING },
		{ Piece::kCndPipboy, PIECE_PIPBOY },
		{ Piece::kCndPipboyMarks, PIECE_PIPBOY_MARKS },
		{ Piece::kRateCardsContainers, PIECE_CONTAINERS },
		{ Piece::kRateCardsWorkbench, PIECE_WORKBENCHES },
		{ Piece::kRateCardsCooking, PIECE_COOKING },
		{ Piece::kRateCardsPipboy, PIECE_PIPBOY },
		{ Piece::kRateBetter, PIECE_BETTER },
		{ Piece::kRateSort, PIECE_SORT_RATE },
		{ Piece::kAccuracyCardsContainers, PIECE_CONTAINERS },
		{ Piece::kAccuracyCardsWorkbench, PIECE_WORKBENCHES },
		{ Piece::kAccuracyCardsCooking, PIECE_COOKING },
		{ Piece::kAccuracyCardsPipboy, PIECE_PIPBOY },
		{ Piece::kAccuracySort, PIECE_SORT_ACCURACY },
		{ Piece::kRangeCardsContainers, PIECE_CONTAINERS },
		{ Piece::kRangeCardsWorkbench, PIECE_WORKBENCHES },
		{ Piece::kRangeCardsCooking, PIECE_COOKING },
		{ Piece::kRangeCardsPipboy, PIECE_PIPBOY },
		{ Piece::kBenchItemList, PIECE_BENCH_ITEM_LIST },
		{ Piece::kBenchModLists, PIECE_BENCH_MOD_LISTS },
		{ Piece::kStockMerchant, PIECE_STOCK_MERCHANT },
		{ Piece::kStockLinked, PIECE_STOCK_LINKED },
	};

	// What a setting's sentence says in place of a piece's name, after "no
	// effect on" and after "Still changes" or "Still works for", see
	// SettingLines in hxef/Text.h.
	inline constexpr PieceWords PHRASES[]{
		{ Piece::kGunWear, PHRASE_GUN_WEAR },
		{ Piece::kFireRate, PHRASE_FIRE_RATE },
		{ Piece::kFireRateNpcGuns, PHRASE_NPC_GUNS },
		{ Piece::kFireSound, PHRASE_FIRE_SOUND },
		{ Piece::kCritMeter, PHRASE_CRIT_METER },
		{ Piece::kNpcCrits, PHRASE_NPC_CRITS },
		{ Piece::kAccuracy, PHRASE_ACCURACY },
		{ Piece::kCrosshair, PHRASE_CROSSHAIR },
		{ Piece::kVatsAccuracy, PHRASE_VATS_ACCURACY },
		{ Piece::kRange, PHRASE_RANGE },
		{ Piece::kJamShot, PHRASE_JAM_SHOT },
		{ Piece::kJamReload, PHRASE_JAM_RELOAD },
		{ Piece::kTraderRepairs, PHRASE_TRADER_REPAIRS },
		{ Piece::kMeleeWear, PHRASE_MELEE_WEAR },
		{ Piece::kMotorWear, PHRASE_MOTOR_WEAR },
		{ Piece::kWornLoot, PHRASE_WORN_LOOT },
		{ Piece::kWorldLoot, PHRASE_WORLD_LOOT },
		{ Piece::kModlessLoot, PHRASE_MODLESS_LOOT },
	};

	// The places no mod takes anything from, each by its row's part, with what
	// its log line says beyond the trace logs: while NEC's hook is written,
	// while it is not, and once a recheck cut it.
	inline constexpr hxef::PartRow TRACE_PARTS[]{
		{ Part::kTrace },
		{ Part::kBenchMessages, std::nullopt,
			" It only shows NEC's 2 messages when MODIFY opens nothing, so repairs are not affected.",
			" NEC's 2 messages when MODIFY opens nothing stay off, so repairs are not affected.",
			" NEC's 2 messages when MODIFY opens nothing show only while the call reaches NEC, so repairs are not affected." },
		{ Part::kTraderKeys, std::nullopt,
			" It only keeps REPAIR's key out of a UI replacer's own button combinations, so trader repairs are not affected.",
			" REPAIR's key may answer a UI replacer's own button combinations, so trader repairs are not affected.",
			" REPAIR's key may answer a UI replacer's own button combinations again, so trader repairs are not affected." },
		{ Part::kFertilizerNeeds, std::nullopt,
			" It only shows what the Fertilizer row needs, so making Fertilizer is not affected.",
			" The Fertilizer row does not show what it needs, so making Fertilizer is not affected.",
			" The Fertilizer row shows what it needs only while the call reaches NEC, so making Fertilizer is not affected." },
		{ Part::kTraderSignBack, std::nullopt,
			" It only gives the trader repair sign the list's background under the list and lets you move the sign, so trader repairs are not affected.",
			" The trader repair sign shows above the trader's list and stays at its own place, so trader repairs are not affected.",
			" The trader repair sign shows above the trader's list from now on and stays at its own place, so trader repairs are not affected." },
		{ Part::kFoodTakeOrder, std::nullopt,
			" It only makes a take or store of food in a container move the piece its stack shows, so food spoiling is not affected.",
			" A take or store of food in a container moves another piece than its stack shows, as in vanilla, so food spoiling is not affected.",
			" A take or store of food in a container moves another piece than its stack shows from now on, as in vanilla, so food spoiling is not affected." },
	};

	// Every part from kPerks on in Hxef Core's shape: the 3 tables of names
	// joined, then TRACE_PARTS.
	inline constexpr auto PART_ROWS = [] {
		std::array<hxef::PartRow, PART_COUNT - 1> rows{};
		std::size_t                               i = 0;
		for (const auto table : { std::span<const PartRow>{ PLAY_PARTS }, std::span<const PartRow>{ LOOT_PARTS }, std::span<const PartRow>{ UI_PARTS } }) {
			for (const auto& row : table) {
				rows[i++] = { row.part, row.name };
			}
		}
		for (const auto& row : TRACE_PARTS) {
			rows[i++] = row;
		}
		return rows;
	}();

	static_assert(PartsInOrder(PLAY_PARTS, Part::kPerks, Part::kFertilizer));
	static_assert(PartsInOrder(LOOT_PARTS, Part::kSpawn, Part::kGifts));
	static_assert(PartsInOrder(UI_PARTS, Part::kCardCnd, Part::kTips));
	static_assert(std::size(PLAY_PARTS) + std::size(LOOT_PARTS) + std::size(UI_PARTS) + std::size(TRACE_PARTS) == PART_ROWS.size());
	static_assert(hxef::PartsInOrder(PART_ROWS));

	// The names of the pieces shown by a name of their own, the 3 tables
	// joined in Hxef Core's shape: play, armor, then the menus.
	inline constexpr auto PIECE_NAMES = [] {
		std::array<hxef::Text::PieceWords, std::size(PLAY_PIECES) + std::size(ARMOR_PIECES) + std::size(UI_PIECES)> names{};
		std::size_t i = 0;
		for (const auto table : { std::span<const PieceWords>{ PLAY_PIECES }, std::span<const PieceWords>{ ARMOR_PIECES }, std::span<const PieceWords>{ UI_PIECES } }) {
			for (const auto& row : table) {
				names[i++] = { row.piece, row.words };
			}
		}
		return names;
	}();
}
