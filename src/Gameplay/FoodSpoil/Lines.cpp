#include "Gameplay/FoodSpoil/Food.h"

#include "Condition/Condition.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/FoodSpoil/Kinds.h"
#include "Gameplay/FoodSpoil/Stamp.h"

#include <cstdint>
#include <vector>

namespace FoodSpoil
{
	namespace
	{
		// The line health at CND 0.1, which only CND decimals shows. It stays
		// above SPOILED_HEALTH, so the stack keeps off the spoiled line.
		constexpr float LEAST_LINE = 0.0015F;

		// What a walk changed on 1 food, printed once the lock is let go.
		struct Changed
		{
			RE::TESBoundObject* food;
			std::uint32_t       written;
			std::uint32_t       taken;
			bool                ordered;
		};

		// The line health of a stack whose card shows a_tenths of a percent:
		// none at 1000, LEAST_LINE at 1, else a_tenths / 1000. The same
		// number always gives the same float.
		float LineHealth(std::uint32_t a_tenths)
		{
			if (a_tenths >= Condition::FULL_TENTHS) {
				return Condition::INVALID_HEALTH;
			}
			if (a_tenths <= 1) {
				return LEAST_LINE;
			}
			return static_cast<float>(a_tenths) / static_cast<float>(Condition::FULL_TENTHS);
		}
	}

	float WantedLine(Kind a_kind, float a_freshness)
	{
		if (!Settings::NecOn() || !Settings::bFoodSpoils.GetValue() || Settings::iFoodStacks.Form() != Settings::FoodStacks::kByCnd ||
			a_kind == Kind::kNever || !(a_freshness > 0.0F)) {
			return Condition::INVALID_HEALTH;
		}
		// Read as the card reads it, see ItemCard::FoodTenths.
		return LineHealth(Condition::CardTenths(a_freshness, false));
	}

	bool SetLine(RE::ExtraDataList& a_extra, float a_health)
	{
		const auto now = a_extra.GetHealthPerc();
		if (a_health < 0.0F) {
			if (!(now > SPOILED_HEALTH)) {
				return false;
			}
			a_extra.SetHealthPerc(Condition::INVALID_HEALTH);
			return true;
		}
		// Exact, as vanilla's compare is.
		if (now == a_health) {
			return false;
		}
		a_extra.SetHealthPerc(a_health);
		return true;
	}

	bool IsLineHealth(float a_health, const RE::ExtraDataList* a_extra)
	{
		return a_health > SPOILED_HEALTH && StampOf(a_extra).has_value();
	}

	void Unline(RE::BGSInventoryItem::Stack& a_stack)
	{
		if (auto* extra = a_stack.extra.get(); extra && IsLineHealth(extra->GetHealthPerc(), extra)) {
			SetLine(*extra, Condition::INVALID_HEALTH);
		}
	}

	std::vector<RE::TESBoundObject*> SyncLines(RE::TESObjectREFR& a_ref, float a_today)
	{
		std::vector<RE::TESBoundObject*> foods;
		auto*                            inv = a_ref.inventoryList;
		if (!inv) {
			return foods;
		}
		// Asked before the lock, since it may read a_ref's own extra data.
		const auto           fridge = IsFridgeRef(&a_ref);
		const auto           ordering = Settings::NecOn() && Settings::bFoodSpoils.GetValue();
		const auto           order = Settings::iFoodStacks.Form();
		std::vector<Changed> changes;
		{
			const RE::BSAutoWriteLock l(inv->rwLock);
			for (auto& item : inv->data) {
				// Only a food with a stamped stack has a line to keep, and
				// food is an ingestible.
				if (!item.object || !item.object->Is(RE::ENUM_FORM_ID::kALCH) || !HasStamp(item)) {
					continue;
				}
				Changed change{ item.object, 0, 0, ordering && OrderStacks(item, order) };
				const auto kind = KindOf(*item.object);
				for (auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
					auto* extra = stack->extra.get();
					if (!extra || !StampOf(extra)) {
						continue;
					}
					const auto wanted = WantedLine(kind, FreshnessIn(kind, extra, fridge, a_today));
					if (SetLine(*extra, wanted)) {
						(wanted < 0.0F ? change.taken : change.written)++;
					}
				}
				if (change.ordered || change.written > 0 || change.taken > 0) {
					changes.push_back(change);
				}
			}
		}
		for (const auto& change : changes) {
			foods.push_back(change.food);
			Trace::Line("food", "{:s} in [{:08X}]: {:d} stacks got a line health, {:d} lost one{:s}", Trace::Form{ change.food },
				a_ref.formID, change.written, change.taken, change.ordered ? ", its stacks put in order" : "");
		}
		return foods;
	}
}
