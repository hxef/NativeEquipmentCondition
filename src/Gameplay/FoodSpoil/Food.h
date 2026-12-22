#pragma once

#include "Core/Parts.h"
#include "Core/Settings/Settings.h"
#include "Gameplay/FoodSpoil/Kinds.h"

#include "hxef/Plugin.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

// What the folder's files share. Private to this folder.
namespace FoodSpoil
{
	// The fridge list, in FridgeList.cpp. Containers named in a file in
	// Data/F4SE/Plugins/NEC/Fridge/, 1 base form a line in the form
	// hxef/ListFiles.h gives. Food in them spoils at fFridgeSpoilSpeed. NEC
	// ships NEC_Default.ini there with the vanilla fridges and coolers.
	void LoadFridges();

	// Forgets the list, so no container is a fridge until LoadFridges runs.
	void UnloadFridges();

	// Whether a_base, a container's base form, is on the list. Safe from any
	// thread, see hxef/Snapshot.h.
	[[nodiscard]] bool IsFridge(const RE::TESForm& a_base);

	// Fridges, in Fridge.cpp. Food in a fridge keeps a stamp of its own: a
	// day as far back as makes its days spent so far read the same at
	// fFridgeSpoilSpeed. A store writes it and a take writes the plain stamp
	// back, so the days spent carry over both ways. A slider change makes
	// stored food read more or fewer days spent. A script can switch 1
	// container's cooling on or off with SetFridge, whatever the list says,
	// and the switch rewrites the stamps inside as a store or a take would,
	// so every reader reads them by IsFridgeRef. IsFridgeRef and InOpenFridge
	// are in FoodSpoil.h, since the fridge icon asks them too.

	// Whether a_extra's stack is in a_holder and a_holder is a fridge. A
	// stack the player holds too reads as out of it.
	[[nodiscard]] bool InFridge(const RE::TESObjectREFR* a_holder, const RE::ExtraDataList* a_extra);

	// The stamp in a fridge of food stamped a_start outside one, on a_today.
	[[nodiscard]] float Chill(float a_start, float a_today);

	// The plain stamp of food stamped a_stamp in a fridge, on a_today.
	[[nodiscard]] float Thaw(float a_stamp, float a_today);

	// The door's rewrite for a stack of a_object going into a fridge,
	// a_into, or out of one, with its plain stamp a_start.
	void Restamp(RE::ExtraDataList& a_extra, const RE::TESBoundObject& a_object, std::uint32_t a_count, float a_start, bool a_into,
		float a_today);

	// Stamps the food on each character or creature that dies, in Bodies.cpp.
	// Once, since the event source lasts as long as the game.
	void WatchBodies();

	// Stamps every food in a_holder's inventory that spoils and has no stamp
	// yet on a_today, with the starting freshness it waited with, and returns
	// how many stacks, in Bodies.cpp. a_died says a_holder just died, so food
	// it carried with none rolls one as found food. Takes the inventory lock
	// and waits for it, so the caller holds none of the engine's locks.
	std::uint32_t StampHeld(RE::TESObjectREFR& a_holder, float a_today, bool a_died);

	// Takes a name tag that only repeats a food's name off, see TidyStacks,
	// turns food whose time ran out spoiled and brings the order and the line
	// healths of both sides up to date, see SyncLines, as the Pip-Boy, a
	// container or a trade opens, in Sweep.cpp, then has the open lists
	// built again. Once, since UI lasts as long as the game.
	void WatchMenus();

	// Turns every stack in a_ref's inventory whose time ran out spoiled,
	// and returns the foods it wrote. The engine writes each stack, folds
	// the spoiled ones into 1 and, for the player, has the Pip-Boy list the
	// food again.
	std::vector<RE::TESBoundObject*> SweepRanOut(RE::TESObjectREFR& a_ref, float a_today);

	// Forgets which foods' stamped stacks the food trace log already
	// printed, in Sweep.cpp, so a load prints them again.
	void ForgetStackTrace();

	// a_percent, 0 to 100, as a share from 0 to 1. For iSpoiledHealing and
	// iSpoiledHunger as they count.
	[[nodiscard]] inline float ShareOf(std::int32_t a_percent)
	{
		return static_cast<float>(a_percent) / 100.0F;
	}

	// Patches eating, in Eat.cpp: spoiled food gives SpoiledShare of the
	// food's healing and bonuses, and more rads than the food's own. a_group
	// is the part of its places, which go in together.
	void InstallEat(Part a_group);

	// Forgets which food the player last ate spoiled, in Eat.cpp.
	void ForgetEaten();

	// Patches Survival's read of a food's caps value, in Hunger.cpp: spoiled
	// food the player eats in Survival fills iSpoiledHunger % of the hunger
	// and thirst its fresh food fills. a_group is the part of its place.
	void InstallHunger(Part a_group);

	// Notes that the player just ate spoiled a_food in Survival, for
	// Survival's read of its value. Returns whether Hunger.cpp's place runs.
	bool NoteSpoiledMeal(const RE::TESBoundObject& a_food);

	// Forgets every note, for a load or a new game.
	void ForgetMeals();

	// Adds Survival's disease risk for spoiled a_food, in Sickness.cpp, at
	// Survival's read of the meal: a_meal is the frame of its script's
	// ProcessSingleFoodItem. The meal's risk becomes iSpoiledSicknessMult
	// times the fresh food's, and that many times the smallest any food has
	// for food with none of its own.
	void AddSickness(RE::BSScript::IVirtualMachine& a_vm, const RE::BSScript::StackFrame& a_meal, const RE::TESBoundObject& a_food);

	// Forgets which disease risks the load order's food carries, so the next
	// spoiled meal measures them again.
	void UnloadSickness();

	// Measures what the rads of spoiled food go through, in Rads.cpp, once
	// LoadKinds ran.
	void LoadRads();

	// Forgets it, so spoiled food adds no rads until LoadRads runs.
	void UnloadRads();


	// Patches cooking and chemistry stations, in Cook.cpp: their rows leave
	// spoiled food out, and a build takes fresh pieces only. a_group is the
	// part of its places, which go in together.
	void InstallCook(Part a_group);

	// The keywords of a cooking and a chemistry station's furniture, by
	// editor ID. Both stations open the cooking menu.
	inline constexpr const char* COOKING = "WorkbenchCooking";
	inline constexpr const char* CHEMISTRY = "WorkbenchChemlab";

	// Whether a_menu is the cooking menu of a bench whose furniture has the
	// keyword a_editorID. The weapon, armor, power armor and robot benches
	// run the same code and answer false.
	[[nodiscard]] bool StationHas(const RE::WorkbenchMenuBase& a_menu, const char* a_editorID);

	// A stack of food in a container a station reaches.
	struct HeldStack
	{
		RE::NiPointer<RE::TESObjectREFR>       holder;
		RE::TESBoundObject*                    food;
		RE::BSTSmartPointer<RE::ExtraDataList> extra;
		std::uint32_t                          count;
		float                                  freshness;
	};

	// The stacks of food that Spoils in a_station's containers, of a_food
	// alone when one is given, in Cook.cpp. Fresh ones on a_today when
	// a_fresh, else the spoiled and the ones whose time ran out. Read at the
	// fridge speed in a fridge, in the containers' order and each chain's
	// own.
	[[nodiscard]] std::vector<HeldStack> StationStacks(const RE::WorkbenchMenuBase& a_station, const RE::TESBoundObject* a_food, bool a_fresh,
		float a_today);

	// Takes up to a_most pieces of a_stack out of its container, and returns
	// how many it took.
	std::uint32_t Take(const HeldStack& a_stack, std::uint32_t a_most);

	// Patches chemistry stations, in Fertilizer.cpp: a Fertilizer row under
	// Utility turns iSpoiledPerFertilizer spoiled food in reach into 1 of the
	// vanilla loose fertilizer. a_group is the part of its places, which go in
	// together.
	void InstallFertilizer(Part a_group);

	// What the Fertilizer row makes, as a sentence for NEC.food.log, once
	// game data has loaded. Empty while its places are out.
	[[nodiscard]] std::string FertilizerSentence();

	// Puts all stamped stacks of a_item first, in Order.cpp: the earliest
	// day first, or the latest at kFreshestFirst, so the top stack is the one
	// a_order puts on top. Stacks with no stamp follow in their own order,
	// but at kFreshestFirst food never carried reads 100 and comes right
	// after the stamped stacks at 100. The caller holds the inventory's write
	// lock. Returns whether a stack moved.
	bool OrderStacks(RE::BGSInventoryItem& a_item, Settings::FoodStacks a_order);

	// Patches the container menu's take and store, in Order.cpp: a take or
	// store of fewer than all pieces of a food line moves the stack the line
	// shows, as a trade does. a_group is the part of its place.
	void InstallTakeOrder(Part a_group);

	// The lines of By CND, in Lines.cpp. A menu shows the stacks of an item
	// as 1 line while vanilla's compare of their extra data finds no
	// difference. That compare skips the time left, where the stamp sits, and
	// tells health apart by an exact compare. So at By CND each fresh stamped
	// stack carries a line health, its CND to 0.1% / 100, and each 0.1% gets a
	// line of its own while stacks of the same CND share one. At iCndDecimals
	// 0 stacks at 97.4% and 97.2% are 2 lines that both read 97%.
	// Spoiled food keeps its own health and its 1 line. A stamped stack has
	// no other health, so a stamp and a health above SPOILED_HEALTH is a line
	// health, see IsLineHealth in FoodSpoil.h, and every other health reader
	// of food stops at the stamp. The door, StampAt and SetFreshness write it
	// as a stack is stamped or arrives, SyncLines as a list opens and
	// SyncCarried as a setting changes or a save loads. The same calls take
	// it off once By CND, food spoiling or bNecOn is off.

	// The line health a stamped stack of a_kind at a_freshness carries now:
	// its LineHealth at By CND while bNecOn and food spoiling are on, else
	// none, Condition::INVALID_HEALTH. None for food whose time ran out.
	[[nodiscard]] float WantedLine(Kind a_kind, float a_freshness);

	// Writes a_health as a_extra's line health, or takes it off for
	// Condition::INVALID_HEALTH. Returns whether it changed.
	bool SetLine(RE::ExtraDataList& a_extra, float a_health);

	// Orders every food of a_ref by iFoodStacks while bNecOn and food
	// spoiling are on, and brings the line health of each stamped stack up
	// to date, whatever the switches say. Returns the foods it changed, whose
	// lines an open list builds again. Takes the inventory's write lock, so
	// the caller holds none.
	std::vector<RE::TESBoundObject*> SyncLines(RE::TESObjectREFR& a_ref, float a_today);

	// Takes a name tag off a_extra's food of a_object when the tag only
	// repeats the food's own name, in NameTag.cpp. A tag with a message, a
	// quest, a name the player typed or another name stays. Returns whether
	// it took one off. a_count, a_holder (0 for none) and a_when are for the
	// food trace log.
	bool DropPlainName(RE::ExtraDataList& a_extra, const RE::TESBoundObject& a_object, std::uint32_t a_count, RE::TESFormID a_holder,
		std::string_view a_when);

	// Takes such a tag off every food stack in a_ref's inventory, in
	// NameTag.cpp, and returns each food it took one off. For a save that
	// holds tagged stacks already. Takes the inventory lock, so the caller
	// holds none.
	std::vector<RE::TESBoundObject*> TidyStacks(RE::TESObjectREFR& a_ref);

	// NEC.food.log, in FoodLog.cpp: what food spoiling does in this game.
	// The lists add their lines as they load, into these parts, and
	// WriteFoodLog writes the parts under the settings in force.
	enum class LogPart : std::uint8_t
	{
		kFridges,
		kFoodFiles,
		kRads,
		kFoods,
	};

	// 1 line into a_part.
	void Note(LogPart a_part, std::string_view a_line);

	// A line the list reader gives about a Food or Fridge file, into a_part
	// and into NEC.log, which is written with food spoiling off too. A
	// skipped line is a warning there, as for the other list files.
	void SayListLine(LogPart a_part, const std::string& a_line);

	// A file's summary into a_part, ahead of the lines Note gave it since
	// the last summary, so the file's skipped lines follow it.
	void NoteFile(LogPart a_part, std::string_view a_line);

	// Writes NEC.food.log whole beside NEC.log, and returns whether it did.
	// On the engine's thread, as the lists load there.
	bool WriteFoodLog();

	// Whether WriteFoodLog wrote the file since the lists last loaded.
	[[nodiscard]] bool FoodLogWritten();

	// Forgets every part, before the lists load again.
	void ForgetFoodLog();

	// Has the Pip-Boy list a_food again with its CND as of now, through a
	// write that changes nothing on the player's 1st stamped stack of it, in
	// Order.cpp. Takes the inventory lock, so the caller holds none.
	void Relist(RE::TESObjectREFR& a_player, RE::TESBoundObject& a_food);
}
