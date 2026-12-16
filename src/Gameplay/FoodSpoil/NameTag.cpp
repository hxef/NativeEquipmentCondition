#include "Gameplay/FoodSpoil/Food.h"

#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"

#include <cstddef>
#include <cstdint>
#include <string_view>
#include <utility>
#include <vector>

// Vanilla may keep the name it shows for a world item that carries a health
// in display name data, type 0x99. Worn loot gives found food a health on the
// first look, so a food picked up after a look can keep a tag that only
// repeats its own name. Vanilla's menus then list it apart from the same food
// with no tag, as 2 stacks. NEC takes such a tag off right after the food is
// added, see Order, and as a menu opens, for saves that hold tagged stacks
// already. A world item keeps its tag, which changes nothing there.
namespace FoodSpoil
{
	namespace
	{
		// Whether a_extra holds a name tag with no message, no quest and no
		// name the player typed, whose name is a_object's own. Read under the
		// list's own lock.
		bool PlainTag(const RE::ExtraDataList& a_extra, const RE::TESBoundObject& a_object)
		{
			const auto             own = RE::TESFullName::GetFullName(a_object);
			const RE::BSAutoReadLock l(a_extra.extraRWLock);
			const auto* text = static_cast<const RE::ExtraTextDisplayData*>(a_extra.extraData.GetByType(RE::EXTRA_DATA_TYPE::kTextDisplayData));
			if (!text || text->displayNameText || text->ownerQuest || text->textPairs ||
				text->ownerInstance.underlying() != std::to_underlying(RE::ExtraTextDisplayData::DisplayDataType::kUninitialized)) {
				return false;
			}
			const char* name = text->displayName.c_str();
			return !own.empty() && name && std::string_view{ name } == own;
		}

		// Picks a stack with a plain name tag.
		class TaggedStack final :
			public RE::BGSInventoryItem::StackDataCompareFunctor
		{
		public:
			explicit TaggedStack(const RE::TESBoundObject& a_object) noexcept :
				object(a_object)
			{}

			bool CompareData(const RE::BGSInventoryItem::Stack& a_stack) override
			{
				const auto* extra = a_stack.extra.get();
				return extra && PlainTag(*extra, object);
			}

		private:
			const RE::TESBoundObject& object;
		};

		// Takes the plain name tag off the whole stack it is handed.
		class Untag final :
			public RE::BGSInventoryItem::StackDataWriteFunctor
		{
		public:
			explicit Untag(RE::TESFormID a_holder) noexcept :
				holder(a_holder)
			{
				shouldSplitStacks = false;
			}

			void WriteDataImpl(RE::TESBoundObject& a_object, RE::BGSInventoryItem::Stack& a_stack) override
			{
				if (a_stack.extra && DropPlainName(*a_stack.extra, a_object, a_stack.count, holder, "as a menu opened")) {
					done = true;
				}
			}

			RE::TESFormID holder;
			bool       done{ false };
		};

		// The foods in a_ref's inventory with stacks that carry a plain name
		// tag, and how many such stacks each has.
		std::vector<std::pair<RE::TESBoundObject*, std::size_t>> Tagged(RE::TESObjectREFR& a_ref)
		{
			std::vector<std::pair<RE::TESBoundObject*, std::size_t>> found;
			auto*                                                    inv = a_ref.inventoryList;
			if (!inv) {
				return found;
			}
			const RE::BSAutoReadLock l(inv->rwLock);
			for (auto& item : inv->data) {
				if (!item.object || !Spoils(*item.object)) {
					continue;
				}
				std::size_t stacks = 0;
				for (const auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
					if (stack->extra && PlainTag(*stack->extra, *item.object)) {
						stacks++;
					}
				}
				if (stacks > 0) {
					found.emplace_back(item.object, stacks);
				}
			}
			return found;
		}
	}

	bool DropPlainName(RE::ExtraDataList& a_extra, const RE::TESBoundObject& a_object, std::uint32_t a_count, RE::TESFormID a_holder,
		std::string_view a_when)
	{
		if (!PlainTag(a_extra, a_object)) {
			return false;
		}
		// Vanilla's own removal frees the data under the list's write lock.
		// NEC keeps no pointer to it.
		if (!a_extra.RemoveByType(static_cast<std::uint8_t>(RE::EXTRA_DATA_TYPE::kTextDisplayData))) {
			return false;
		}
		const Trace::Form name{ &a_object };
		if (a_holder) {
			Trace::Line("food", "{:s} x{:d} in the inventory of [{:08X}] lost a name tag that only repeated its name, {:s}", name,
				a_count, a_holder, a_when);
		} else {
			Trace::Line("food", "{:s} x{:d} lost a name tag that only repeated its name, {:s}", name, a_count, a_when);
		}
		return true;
	}

	std::vector<RE::TESBoundObject*> TidyStacks(RE::TESObjectREFR& a_ref)
	{
		// Through the engine's own stack writer, as the sweep spoils food,
		// so it merges the stacks that now match and has the Pip-Boy list
		// the food again.
		std::vector<RE::TESBoundObject*> tidied;
		for (const auto& [object, stacks] : Tagged(a_ref)) {
			TaggedStack tagged{ *object };
			for (std::size_t i = 0; i < stacks; i++) {
				Untag untag{ a_ref.formID };
				a_ref.FindAndWriteStackDataForInventoryItem(object, tagged, untag);
				if (!untag.done) {
					break;
				}
				if (i == 0) {
					tidied.push_back(object);
				}
			}
		}
		return tidied;
	}
}
