#pragma once

#include "Gameplay/SpawnCondition/SpawnCondition.h"

#include "hxef/Plugin.h"
#include "hxef/Save.h"

// What marks a save being applied, a game recording no change, a console
// command, a script giving an item and a restock, and the scope that raises
// such a mark. Private to this folder.
namespace SpawnCondition
{
	// The scope that raises a thread's mark, whether a save is being applied,
	// so nothing rolls, and whether the game records no change now: Hxef
	// Core's, see hxef/Save.h.
	using hxef::Save::Loading;
	using hxef::Save::NotRecording;
	using hxef::Save::Scoped;

	// Whether this thread is part way through a console command, see
	// g_runningConsoleCommand in Guards.cpp.
	bool FromConsole();

	// Whether this inventory is one the player is filling from the console,
	// their own or whatever they clicked on. Narrower than a command running:
	// placeatme builds a whole character and its loadout in the same call,
	// and that loadout is ordinary loot. A character the console has clicked
	// counts as the player's pick, so gear resurrect or recycleactor gives it
	// again arrives new. Only reached while a command runs, on the engine's
	// thread, so reading the console's selection is safe.
	bool ConsoleTarget(const RE::BGSInventoryList* a_list);

	// Whether this thread is running a script's AddItem or RemoveItem, see
	// g_runningScriptTransfer in Guards.cpp. A quest pays its reward out this
	// way.
	bool FromScript();

	// Whether that script is handing over a gift: a quest item, or anything
	// a character gives away, see Giver in Guards.cpp. Asks a_extra whether
	// it is a quest item, which follows an item inside a container back to
	// its own reference.
	bool GiftFromScript(const RE::ExtraDataList& a_extra);

	// Whether nothing but the add in progress can reach a stack, which it has
	// to be before Roll writes it and SplitOff in Roll.cpp splits it after the
	// add. A stack built for one add lives on the caller's stack frame with no
	// smart pointer holding it. But the engine also copies every stack of an
	// item from one inventory into another, a workbench gathering its linked
	// containers for example, and the copy shares its extra data list with the
	// original, so splitting it would leave 2 inventories disagreeing about the
	// same weapons. A stack a save holds is already held by its item, so it
	// never counts either. A line the fill writes straight into a list is not
	// private but is rolled and split in place, since the fill gave it a fresh
	// extra data list, see RollPlainLines in SpawnCondition.cpp.
	bool Private(const RE::BGSInventoryItem::Stack& a_stack);

	// The restock this thread is part way through when a_list is the chest
	// being restocked, see ScopedRestock, or nothing.
	const Restock* Restocking(const RE::BGSInventoryList* a_list);

	// Patches the call that runs console commands and a script's AddItem and
	// RemoveItem, and says so in the log.
	void InstallGuards();
}
