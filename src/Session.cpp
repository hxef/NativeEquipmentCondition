#include "Session.h"

#include "Condition/ArmorWear/ArmorWear.h"
#include "Condition/CraftingPerks/CraftingPerks.h"
#include "Condition/Materials/Materials.h"
#include "Condition/Provenance/Provenance.h"
#include "Condition/WeaponWear/WeaponWear.h"
#include "Core/ScriptEvents.h"
#include "Core/Text/Text.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FireRate/FireRate.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/InHand.h"
#include "Gameplay/Jam.h"
#include "Papyrus/Papyrus.h"
#include "UI/Hud/HudParts/HudParts.h"
#include "UI/Repair/Columns/Columns.h"

#include "hxef/Events.h"
#include "hxef/Log.h"

#include <atomic>
#include <chrono>
#include <cstdint>

namespace Session
{
	namespace
	{
		// -------------------------------------------------------------------
		// The main menu and loading screens
		// -------------------------------------------------------------------

		// Set while a game could begin with no save load or new game message,
		// as a coc from the main menu does. 0 means nothing is due, 1 that the
		// main menu opened and 2 that a loading screen opened after it. A quit's
		// own loading screen opens before the main menu, so it closes at 1.
		std::atomic<int> g_unmeasured{ 0 };

		// A loading screen that opened after the main menu measures the load
		// order again when it closes, unless a save load or new game came
		// first, since a coc from there starts a game with no load or new game
		// message. Hxef Core says the main menu opened and drops the last
		// session's readings through hxef::OnMainMenu, in 1 task queued after
		// this sink's work. Every loading screen reads the scrap lists again as
		// it closes, so wear follows an item a quest script added during play
		// before the next bench visit, see Materials::ReadScrapLists. Queued,
		// since the game sends this while it works on its menus.
		class MainMenuSink : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
		{
		public:
			F4_HEAP_REDEFINE_NEW(MainMenuSink);

		private:
			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent& a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
			{
				// Events pushed under an inventory lock, as a loot roll's, wait
				// for a kick, and every menu that opens or closes is one.
				ScriptEvents::KickIfWaiting();
				if (a_event.opening && a_event.menuName == RE::MainMenu::MENU_NAME) {
					g_unmeasured = 1;
					// Here, before any task runs, so a write's work queued in the
					// game before is dropped.
					ScriptEvents::Bump();
				} else if (a_event.opening && a_event.menuName == RE::LoadingMenu::MENU_NAME) {
					int menuOpened = 1;
					g_unmeasured.compare_exchange_strong(menuOpened, 2);
				} else if (int loadingOpened = 2; a_event.menuName == RE::LoadingMenu::MENU_NAME && g_unmeasured.compare_exchange_strong(loadingOpened, 0)) {
					// Long after every data ready handler returned. A save load
					// closes it after kPreLoadGame cleared the flag.
					hxef::Events::Later([] {
						REX::INFO("A loading screen closed with no save load or new game since the main menu opened, as after a coc from there, so NEC measures the load order again.");
						Trace::Mark("COC", "a loading screen closed with no save load or new game since the main menu opened");
						ArmorWear::MeasureModsAgain();
						MeasureAgain();
						WeaponWear::MeasureAgain();
					});
				} else if (!a_event.opening && a_event.menuName == RE::LoadingMenu::MENU_NAME) {
					hxef::Events::Later([] { Materials::ReadScrapLists(); });
				}
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	// -------------------------------------------------------------------
	// Forgetting the last game
	// -------------------------------------------------------------------

	// What play remembers belongs to 1 game, so another save or a new game
	// starts without it, and NEC.log counts the repair boxes without gains.
	void ForgetPlay()
	{
		Jam::Unload();
		FireRate::Unload();
		InHand::Unload();
		HudParts::Weapon::Forget();
		WeaponWear::ForgetOwed();
		FoodSpoil::ForgetPlay();
		ScriptEvents::Forget();
		Papyrus::EndGame();
		Columns::SayLeftOut();
	}

	// -------------------------------------------------------------------
	// Measuring the load order again
	// -------------------------------------------------------------------

	// The recipes, crafting perks, leveled lists and characters, read again in
	// the order of Features.cpp, with the scrap lists read again from the
	// recipes Materials just found. NEC.log gets 1 line naming what moved, and
	// the time it took at debug level.
	void MeasureAgain()
	{
		const auto start = std::chrono::steady_clock::now();
		auto       moved = Materials::MeasureAgain();
		Materials::ReadScrapLists();
		for (auto& said : CraftingPerks::MeasureAgain()) {
			moved.push_back(std::move(said));
		}
		for (auto& said : Provenance::MeasureAgain()) {
			moved.push_back(std::move(said));
		}
		if (!moved.empty()) {
			REX::INFO("Since NEC last measured the load order, another mod changed {:s}.", Text::List(moved, Text::Out::kLog));
		}
		REX::DEBUG("Measured the recipes, crafting perks, leveled lists and characters again in {:d} ms.", static_cast<std::int64_t>(hxef::Log::MsSince(start)));
	}

	// -------------------------------------------------------------------
	// Watching the menus
	// -------------------------------------------------------------------

	void Begins()
	{
		g_unmeasured = 0;
	}

	// UI lasts as long as the game, so the sink is added at the first load
	// only. The first main menu opened before it, and a stat patcher such as
	// RobCo Patcher changes forms after the data loaded handler, so a coc
	// from that menu needs the measure the sink runs.
	void WatchMenus()
	{
		auto* ui = RE::UI::GetSingleton();
		if (hxef::Events::WatchOnce<MainMenuSink>(ui) == hxef::Events::Watched::kNow && ui->GetMenuOpen<RE::MainMenu>()) {
			g_unmeasured = 1;
		}
	}
}
