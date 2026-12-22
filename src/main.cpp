#include "Condition/ArmorWear/ArmorWear.h"
#include "Condition/Materials/Materials.h"
#include "Condition/WeaponWear/WeaponWear.h"
#include "Core/LogFiles/LogFiles.h"
#include "Core/ScriptEvents.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/SpawnCondition/SpawnCondition.h"
#include "Papyrus/Papyrus.h"
#include "UI/Hud/HudParts/HudParts.h"
#include "UI/Inventory/ItemCard/ItemCard.h"
#include "UI/Repair/ConsoleRepair.h"
#include "UI/Roles/Roles.h"

#include "Session.h"

#include "hxef/Movies.h"
#include "hxef/Plugin.h"

#include <string_view>

namespace
{
	// -------------------------------------------------------------------
	// What NEC hands Hxef Core
	// -------------------------------------------------------------------

	// The 5 trace logs, each with the tags whose lines it takes. NEC.trace.log
	// takes every other tag, and NEC.npc.trace.log and NEC.papyrus.trace.log
	// are asked for by name, see TraceLog.h.
	constexpr std::string_view FOOD_TAGS[]{ Trace::FOOD_TAG };

	constexpr hxef::TraceFile TRACE_FILES[]{
		{ "trace.log", "trace", Log::GAME_TRACE_SIZE },
		{ "ui.trace.log", "ui trace", Log::UI_TRACE_SIZE, Trace::UI_TAGS },
		{ "npc.trace.log", "npc trace", Log::NPC_TRACE_SIZE },
		{ "food.trace.log", "food trace", Log::FOOD_TRACE_SIZE, FOOD_TAGS },
		{ "papyrus.trace.log", "papyrus trace", Log::PAPYRUS_TRACE_SIZE },
	};

	// NEC.papyrus.log, which the Papyrus API writes, see Papyrus/Log.h.
	constexpr std::string_view OTHER_LOGS[]{ "papyrus.log" };

	// What a preset does not hold: a setting that only changes what a menu or
	// the HUD shows, so it stays the player's own whatever is picked. Every
	// gameplay rule is held, so a setting added later is held unless it is
	// named here. Each bar's flip is in [HUD]. The 2 price switches are rules
	// kept out on purpose, so a pick never turns one back on. The list points
	// at the settings, so renaming one fails to build instead of making it
	// held.
	constexpr std::string_view NOT_HELD_SECTIONS[]{ "HUD" };
	constexpr const hxef::Settings::Named* NOT_HELD[]{
		&Settings::iWeaponCnd,
		&Settings::iPowerArmorCnd,
		&Settings::iQuickContainerCnd,
		&Settings::iItemCardCnd,
		&Settings::bCardWearRate,
		&Settings::bPowerArmorCardCnd,
		&Settings::iCndDecimals,
		&Settings::bCndColumn,
		&Settings::iRepairBoxRow,
		&Settings::bRepairBoxColumns,
		&Settings::bRepairBoxGains,
		&Settings::iSpareModRows,
		&Settings::bTraderSign,
		&Settings::bFridgeIcon,
		&Settings::bLoadingTips,
		&Settings::bConfirmScroll,
		&Settings::bInspectPrice,
		&Settings::bFusionCorePricesFollowCharge,
		&Settings::bPowerArmorPricesFollowCondition,
	};

	constexpr hxef::Options OPTIONS{
		.name = "NEC",
		.baseIni = "Data/F4SE/Plugins/NEC/Config/NEC.ini",
		.userIni = "Data/F4SE/Plugins/NEC/Config/NEC_custom.ini",
		.textFolder = "Data/F4SE/Plugins/NEC/Translations/",
		.logSize = Log::MAIN_SIZE,
		.traceFiles = TRACE_FILES,
		.quietTags = Trace::QUIET,
		.otherLogs = OTHER_LOGS,
		// The hooked calls take about 1400 bytes in all, so 2048 leaves room.
		.trampolineSize = 2048,
		// The repair question's rows are measured, so a row's text fits.
		.boxRowRoom = true,
		// A pick of a preset says what it did itself.
		.quietDrops = "Presets",
		// The Preset rows of the main page. The master switch is never held.
		.presets = true,
		.presetsNotHeldSections = NOT_HELD_SECTIONS,
		.presetsNotHeld = NOT_HELD,
		.menusCost = "CND stays under Damage, the HUD shows no CND bar or meters, the Pip-Boy fades no worn out names and draws no doll bars, the bench does not fade equipped items, and NEC's settings page cannot answer",
		.boxCost = "a message box mod can draw NEC's repair question see-through",
	};
}

// -------------------------------------------------------------------
// NEC's work at the start's moments
// -------------------------------------------------------------------

void hxef::OnMessage(const F4SE::MessagingInterface::Message& a_msg, Moment a_moment)
{
	using Type = F4SE::MessagingInterface;
	const auto loading = a_msg.type == Type::kPreLoadGame;
	const auto begun = a_msg.type == Type::kPostLoadGame || a_msg.type == Type::kNewGame;
	const auto data = a_msg.type == Type::kGameDataReady && static_cast<bool>(a_msg.data);
	if (a_moment == Moment::kBefore) {
		// The last waiting events and works, before the game writes the save.
		if (a_msg.type == Type::kPreSaveGame) {
			Papyrus::BeforeSave();
		}
		if (loading || a_msg.type == Type::kNewGame) {
			Session::Begins();
			// Scripts the game runs while it loads get no answer about items.
			if (loading) {
				ScriptEvents::CloseForLoad();
			}
			Session::ForgetPlay();
			// The armor mods, measured again for a DLL mod that changed them
			// after game data loaded. It runs before the save's items arrive,
			// since every roll and handover after the load asks which pieces
			// give nothing.
			ArmorWear::MeasureModsAgain();
		}
		// NEC's own menu sink, added before the sinks the rows' Loads add.
		if (data) {
			Session::WatchMenus();
		}
		return;
	}
	if (begun) {
		ScriptEvents::OpenAfterLoad();
		ScriptEvents::KickIfWaiting();
	}
	if (data) {
		ConsoleRepair::Settle();
		ItemCard::SettleCompare();
	}
}

void hxef::OnLoadRecheck(const F4SE::MessagingInterface::Message& a_msg, Moment a_moment)
{
	using Type = F4SE::MessagingInterface;
	const auto loaded = a_msg.type == Type::kPostLoadGame && static_cast<bool>(a_msg.data);
	if (a_moment == Moment::kBefore) {
		// The load order measured again for a DLL mod that changed it after
		// game data loaded, behind the loading screen. A save that did not
		// load leaves every table as it is, and the scrap lists are read
		// again as at every load.
		if (a_msg.type == Type::kNewGame || loaded) {
			Session::MeasureAgain();
		} else {
			Materials::ReadScrapLists();
		}
		WeaponWear::MeasureAgain();
		return;
	}
	ConsoleRepair::Settle();
	ItemCard::SettleCompare();
	// Here and not in a task, so it is done before the player can move an
	// item.
	if (loaded) {
		SpawnCondition::KeepCarriedAfterLoad();
		FoodSpoil::StampCarriedAfterLoad();
	}
}

void hxef::OnMainMenu()
{
	Session::ForgetPlay();
}

void hxef::Movies::OnMovieRecheck(Scaleform::GFx::Movie& a_movie, std::string_view a_file, Moment a_moment)
{
	if (a_moment == Moment::kBefore) {
		// Each load of a movie starts its found and noted lines afresh,
		// whichever features run.
		Roles::OnMovieLoaded(a_movie, a_file);
		// A HUD menu can go without NEC's delete beside another DLL, so its
		// colour targets are let go of before a new HUD or a colour change
		// reaches them, whatever the switch says.
		if (hxef::Movies::IsMovie(a_file, "HUDMenu.swf"sv) || hxef::Movies::IsMovie(a_file, "MainMenu.swf"sv)) {
			HudParts::ForgetOldTargets();
		}
		return;
	}
	if (hxef::Movies::IsMovie(a_file, "MainMenu.swf"sv)) {
		ConsoleRepair::Settle();
		ItemCard::SettleCompare();
	}
}

// -------------------------------------------------------------------
// The plugin loads
// -------------------------------------------------------------------

F4SE_PLUGIN_LOAD(const F4SE::LoadInterface* a_f4se)
{
	// The settings, the logs, the version line, F4SE's messages and the menu
	// movies, see hxef::Run. NEC stays off when it says so.
	if (!hxef::Run(a_f4se, OPTIONS)) {
		return false;
	}

	// The script NEC that other mods call. F4SE takes its bind only now too.
	Papyrus::Install();
	return true;
}
