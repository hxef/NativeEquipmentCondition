#include "Gameplay/FoodSpoil/Food.h"

#include "Core/OtherSide.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/FoodSpoil/Stamp.h"


namespace FoodSpoil
{
	namespace
	{
		// -------------------------------------------------------------------
		// The speed
		// -------------------------------------------------------------------

		float Speed()
		{
			return Settings::fFridgeSpoilSpeed.Held();
		}

		// -------------------------------------------------------------------
		// Who holds a stack
		// -------------------------------------------------------------------

		// Whether a stack in a_ref's inventory has a_extra. The screen may
		// list a copy of the stack, which shares its extra data, so the stacks
		// are matched by that. The engine's read lock lets the thread that
		// writes the list read it too.
		bool Holds(const RE::TESObjectREFR& a_ref, const RE::ExtraDataList* a_extra)
		{
			auto* inv = a_ref.inventoryList;
			if (!inv) {
				return false;
			}
			const RE::BSAutoReadLock l(inv->rwLock);
			for (const auto& item : inv->data) {
				for (const auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
					if (stack->extra.get() == a_extra) {
						return true;
					}
				}
			}
			return false;
		}
	}

	// -------------------------------------------------------------------
	// The stamp in a fridge
	// -------------------------------------------------------------------

	// At the slowest speed the stamp can fall up to 3000 days back, which
	// Stamp.h stores as it does any day.
	float Chill(float a_start, float a_today)
	{
		return a_today - (a_today - a_start) / Speed();
	}

	float Thaw(float a_stamp, float a_today)
	{
		return a_today - (a_today - a_stamp) * Speed();
	}

	void Restamp(RE::ExtraDataList& a_extra, const RE::TESBoundObject& a_object, std::uint32_t a_count, float a_start, bool a_into,
		float a_today)
	{
		const auto day = a_into ? Chill(a_start, a_today) : a_start;
		Stamp(a_extra, day);
		Trace::Line("food", "{:s} x{:d} {:s} a fridge with {:.3f} days spent, stamped day {:.3f}, today is {:.3f}",
			Trace::Form{ &a_object }, a_count, a_into ? "went into" : "came out of", a_today - a_start,
			day, a_today);
	}

	// -------------------------------------------------------------------
	// The card and the quick container
	// -------------------------------------------------------------------

	// A take can hand the player a stack that shares its extra data with the
	// fridge's while the fridge still lists its own, and the door has written
	// the plain stamp on it. So a stack the player holds too reads as out of
	// the fridge.
	bool InFridge(const RE::TESObjectREFR* a_holder, const RE::ExtraDataList* a_extra)
	{
		if (!a_extra || !IsFridgeRef(a_holder) || !Holds(*a_holder, a_extra)) {
			return false;
		}
		const auto* player = RE::PlayerCharacter::GetSingleton();
		return !player || !Holds(*player, a_extra);
	}

	bool InOpenFridge(const RE::ExtraDataList* a_extra)
	{
		const auto fridge = a_extra ? OtherSide::Container() : RE::NiPointer<RE::TESObjectREFR>{};
		return InFridge(fridge.get(), a_extra);
	}

	bool FridgeIconOn()
	{
		return Settings::NecOn() && Settings::bFoodSpoils.GetValue() && Settings::bFridgeIcon.GetValue();
	}
}
