#include "Core/PieceRows.h"
#include "Core/Pieces.h"

#include "hxef/Parts.h"
#include "hxef/Patch/Patch.h"
#include "hxef/Vanilla.h"

#include <cstddef>
#include <optional>
#include <span>
#include <string_view>

// Which pieces each place is. A place that only feeds the trace logs has no
// row. A new place gets a row here, or its part's line never names it.
namespace
{
	using enum Piece;

	// -------------------------------------------------------------------
	// Every place
	// -------------------------------------------------------------------

	// Whether a trader can restock at every build of the barter screen,
	// which only iDaysToRespawnVendor below 1 allows. It is 2 in Fallout4.esm.
	// Read at every call, since a mod can change it, and counted as no until
	// every file has loaded.
	bool RestocksAnyDay()
	{
		const auto days = hxef::g_dataHandler ? hxef::Vanilla::GameInt("iDaysToRespawnVendor"sv) : std::nullopt;
		return days && *days < 1;
	}

	// Every place by the name its patch call gives it, in Features.cpp's
	// order, with each piece a player sees go off while another mod has the
	// place.
	constexpr hxef::PlaceRow PLACES[]{
		// CraftingPerks
		{ "perk chart", { kPerksChart } },
		{ "Pip-Boy perks page", { kPerksPipboy } },
		// WeaponEvents
		{ "fire", { kGunWear } },
		// HealthDamage
		{ "display", { kCardDmgPhysical } },
		{ "attack1", { kDmgMeleePhysical } },
		{ "attack1 health", { kDmgMeleePhysical } },
		{ "attack2", { kDmgGunPhysical } },
		{ "attack2 health", { kDmgGunPhysical } },
		{ "types1", { kDmgMeleeEnergy } },
		{ "types2", { kDmgGunEnergy } },
		{ "types3", { kDmgBlastEnergy } },
		{ "hit effect", { kDmgHitEffects } },
		// The game asks here only whether a blast does more than 0 damage,
		// which a worn weapon's blast still does. Only at 0 condition with
		// fDamageFloor at 0 does NEC's answer differ, and what the vanilla walk
		// over each actor's body parts does then was not read.
		{ "targets", {} },
		{ "damage", { kDmgBlastObjects } },
		{ "hit", { kDmgBlastPhysical } },
		{ "blast targets", { kDmgBlastEffects } },
		{ "blast effect", { kDmgBlastEffects } },
		{ "card health", { kCardDmgEnergy } },
		{ "card types", { kCardDmgEnergy } },
		{ "card mod effects", { kCardDmgModEffects } },
		{ "card effects", { kCardDmgOwnEffects } },
		{ "card blast", { kCardDmgBlast } },
		// Only weapons on a list in NEC/Exclude and damage lines in NEC/Wear
		// read this place, so losing it turns no piece off.
		{ "stack damage", {} },
		// Only a weapon mod's line in NEC/Wear reads these 2, so losing them
		// turns no piece off.
		{ "card stack", {} },
		{ "stack list", {} },
		// ArmorRating
		{ "damage resist", { kArmorDr } },
		{ "one piece rating", { kArmorBestMark } },
		{ "AI desirability", { kArmorNpcRanking } },
		{ "typed resistances", { kArmorEnergyRad } },
		{ "card resistances", { kCardArmorMenus } },
		{ "card resistances compared", { kCardArmorCompare } },
		{ "pipboy card resistances", { kCardArmorPipboy } },
		{ "paper doll resistances", { kCardArmorDoll } },
		// BrokenEquip
		{ "equip check", { kBrokenTakeOff } },
		{ "equip button", { kBrokenTakeOff } },
		{ "put back", { kBrokenPutBack } },
		// ItemValue
		{ "value health", { kPrices } },
		{ "value", { kPrices } },
		// Only items on a list in NEC/Exclude, and a fusion core or a power
		// armor piece while its price switch is off, read this place. Losing
		// it sends them back to selling by a health they carry, and every
		// other price works.
		{ "value form", {} },
		// Scrapping
		{ "bench scrap list", { kScrapBench } },
		{ "bench scrap count", { kScrapBench } },
		{ "workshop scrap box", { kScrapWorkshop } },
		{ "workshop scrap no box", { kScrapWorkshop } },
		{ "workshop scrap count", { kScrapWorkshop } },
		// FireRate
		{ "fire speed", { kFireRate } },
		{ "fire rate", { kFireRate } },
		{ "fire sound", { kFireSound } },
		{ "blade cut", { kFireRate } },
		// CritMeter
		{ "crit meter", { kCritMeter } },
		{ "crit chance", { kNpcCrits } },
		{ "crit roll", { kNpcCrits } },
		// Accuracy
		{ "spread", { kAccuracy } },
		{ "crosshair", { kCrosshair } },
		{ "crosshair size", { kCrosshair } },
		{ "VATS accuracy", { kVatsAccuracy } },
		// Range
		{ "range falloff", { kRange } },
		// Jam
		{ "reload", { kJamReload } },
		// SpawnCondition
		{ "additem locked", { kWornLoot } },
		{ "additem", { kWornLoot } },
		{ "container locked", { kWornLoot } },
		{ "container", { kWornLoot } },
		{ "list build", { kModlessLoot } },
		{ "list rebuild", { kModlessLoot } },
		{ "pickup", { kWornLoot } },
		{ "handover", { kWornLoot } },
		{ "actor handover", { kWornLoot } },
		// Filed under Quest rewards arrive new with no piece, so losing it is
		// told only in NEC.log, and made gear then rolls like loot.
		{ "made at a bench", {} },
		{ "spawndupe", { kConsoleNew } },
		{ "new reference", { kWorldLoot } },
		{ "drop", { kWorldLoot } },
		{ "first attach reroll", { kWorldLoot } },
		{ "respawn reroll", { kWorldLoot } },
		{ "unchanged reroll", { kWorldLoot } },
		{ "enable reroll", { kWorldLoot } },
		{ "reroll mods", { kWorldLoot } },
		{ "spawn container", { kWorldLoot } },
		{ "condition item health", { kWorldLoot } },
		{ "script item health", { kWorldLoot } },
		{ "console commands", { kConsoleNew } },
		{ "script additem", { kGifts } },
		{ "script removeitem", { kGifts } },
		// FoodSpoil
		{ "bite mark", { kFoodBite } },
		{ "spoiled bite effects", { kFoodBite } },
		{ "survival hunger", { kFoodHunger } },
		{ "cook mark open", { kFoodCook } },
		{ "cook mark", { kFoodCook } },
		{ "fresh take", { kFoodCook } },
		{ "fertilizer row", { kFertilizer } },
		{ "fertilizer grey", { kFertilizer } },
		{ "fertilizer refusal", { kFertilizer } },
		{ "fertilizer build", { kFertilizer } },
		// No mod takes anything here, see Part::kFertilizerNeeds. It only lets
		// the place's line say the row's needs show nothing while Fertilizer
		// from spoiled food is off.
		{ "fertilizer calls", { kFertilizer } },
		// No mod takes anything here, see Part::kFoodTakeOrder. It only lets
		// the place's line say the take order does nothing while Food spoils
		// is off.
		{ "food take order", { kFoodSpoils } },
		// ItemCard
		{ "container card", { kCndContainers } },
		{ "examine card", { kCndWorkbench } },
		{ "cooking card", { kCndCooking } },
		{ "pipboy card", { kCndPipboy } },
		{ "pipboy card rebuild", { kCndPipboy } },
		{ "pipboy compare weapon", { kCndPipboyMarks } },
		{ "pipboy compare armor", { kCndPipboyMarks } },
		{ "pipboy compare worn piece", { kCndPipboyMarks } },
		{ "card fire rate", { kRateCards } },
		{ "card fire rate compared", { kRateCards } },
		{ "pipboy card fire rate", { kRateCards } },
		{ "better check types", { kRateBetter } },
		{ "better check equipped types", { kRateBetter } },
		{ "better check fire rate", { kRateBetter } },
		{ "better check equipped fire rate", { kRateBetter } },
		{ "sort mods", { kSortNote } },
		{ "sort fire rate", { kRateSort } },
		{ "card accuracy", { kAccuracyCards } },
		{ "card accuracy compared", { kAccuracyCards } },
		{ "pipboy card accuracy", { kAccuracyCards } },
		{ "sort accuracy", { kAccuracySort } },
		{ "card range", { kRangeCards } },
		{ "card range compared", { kRangeCards } },
		{ "pipboy card range", { kRangeCards } },
		{ "food card effects", { kFoodRows } },
		{ "food pipboy effects", { kFoodRows } },
		{ "food health bar", { kFoodRows } },
		{ "food stat effects", { kFoodRows } },
		{ "food stat effect", { kFoodRows } },
		{ "food health to come", { kFoodRows } },
		// HudParts
		{ "HUD menu delete", { kHudBars } },
		// PickupBar
		{ "pickup prompt state", { kPickupBar } },
		// QuickContainer
		{ "quick container row", { kLootMeters } },
		{ "quick container rows", { kLootMeters } },
		// Workbench
		// No mod takes anything here, see Part::kBenchMessages, so the piece
		// never goes off with this place. It only lets the place's line say
		// NEC's 2 messages do nothing while Workbench repairs is off.
		{ "bench calls", { kBench } },
		// Only the mod lock's last check, since a repair never passes here. A
		// worn item's slots stay shut without it.
		{ "bench try create", { kBenchDetails } },
		// The game and a repair reach it only with a model in the viewer.
		{ "bench highlight part", { kBenchDetails } },
		{ "bench can repair", { kBench } },
		{ "bench switch item", { kBench } },
		{ "bench repair", { kBench } },
		{ "bench item list", { kBenchItemList } },
		{ "bench mod slots", { kBenchModLists } },
		{ "bench mod choices", { kBenchModLists } },
		// The bench's own REPAIR key reads it too, and goes back to the
		// RENAME key without it, so the bench's piece stays on.
		{ "inspect key", { kPipboyRepairs } },
		{ "item list refresh", { kBenchItemList } },
		// Tab and Escape on NEC's boxes. A box keeps its CANCEL button without
		// them, so nothing goes off.
		{ "box keys", {} },
		{ "box pause key", {} },
		// ConfirmScroll
		{ "confirm box messages", { kConfirmScroll } },
		{ "confirm box input", { kConfirmScroll } },
		{ "confirm box keys", { kConfirmScroll } },
		// VendorRepair
		{ "barter messages", { kTraderRepairs } },
		{ "barter key", { kTraderRepairs } },
		{ "barter highlight", { kTraderRepairs } },
		{ "barter list", { kTraderRepairs } },
		// No mod takes anything here either, see Part::kTraderKeys. It only
		// lets the place's line say the key rule does nothing while Trader
		// repairs is off.
		{ "barter input", { kTraderRepairs } },
		// Nor here, see Part::kTraderSignBack. Without it the sign shows as
		// a line above the list, at its own place.
		{ "barter screen delete", { kTraderRepairs } },
		// A restock falls due only as the screen opens, for both kinds of
		// chest. A trade and an investment build the screen again with the
		// game paused, so what was due has already restocked.
		{ "barter screen opens", { kStockMerchant, kStockLinked } },
		{ "barter trade", { kStockMerchant, kStockLinked }, RestocksAnyDay },
		{ "barter investment", { kStockMerchant, kStockLinked }, RestocksAnyDay },
		{ "merchant container restock", { kStockMerchant } },
		{ "linked chest restock", { kStockLinked } },
		// InspectPrice
		{ "inspect price", { kInspectPrice } },
		// ConsoleRepair
		{ "console srm", { kSrm } },
		// LoadingTips
		{ "loading screens", { kTips } },
	};

	// -------------------------------------------------------------------
	// The checks
	// -------------------------------------------------------------------

	// Every place once, with no piece or with pieces of a part, NO_PIECE only
	// filling the end and no piece twice.
	static_assert(hxef::PlacesOnce(PLACES, PIECES));
}

// -------------------------------------------------------------------
// The places for Hxef Core
// -------------------------------------------------------------------

namespace
{
	// The 3 menus whose opens and closes a recheck counts, and the places
	// every open of their menu calls, read off the game. The message that
	// opens the barter screen comes to barter messages and rebuilds both
	// lists through barter list. A workbench's first frame fills its item
	// list through bench item list, which hands the rows to Flash at item
	// list refresh, and so does the Pip-Boy's inspect screen, the same menu.
	// The message that opens the box comes to confirm box messages. Barter
	// screen opens is not here, as the trader's stock needs Trader repairs
	// and Worn loot, which a wait cannot hold off.
	constexpr std::size_t BARTER = 0;
	constexpr std::size_t WORKBENCH = 1;
	constexpr std::size_t BOX = 2;

	constexpr hxef::Patch::WaitMenu WAIT_MENUS[]{
		{ RE::BarterMenu::MENU_NAME, "barter screen"sv },
		{ RE::ExamineMenu::MENU_NAME, "workbench or inspect screen"sv },
		{ RE::ExamineConfirmMenu::MENU_NAME, "confirmation box"sv },
	};

	constexpr hxef::Patch::WaitPlace WAIT_PLACES[]{
		{ "barter messages"sv, BARTER },
		{ "barter list"sv, BARTER },
		{ "bench item list"sv, WORKBENCH },
		{ "item list refresh"sv, WORKBENCH },
		{ "confirm box messages"sv, BOX },
	};
}

std::span<const hxef::Piece> hxef::PiecesAt(std::string_view a_what)
{
	return PiecesIn(PLACES, a_what);
}

std::span<const hxef::Patch::WaitMenu> hxef::Patch::WaitMenus()
{
	return WAIT_MENUS;
}

std::span<const hxef::Patch::WaitPlace> hxef::Patch::WaitPlaces()
{
	return WAIT_PLACES;
}
