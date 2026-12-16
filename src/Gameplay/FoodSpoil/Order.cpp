#include "Gameplay/FoodSpoil/FoodSpoil.h"

#include "Gameplay/FoodSpoil/Food.h"
#include "Gameplay/FoodSpoil/Stamp.h"

#include "hxef/Forms.h"

#include <algorithm>
#include <cstddef>
#include <optional>
#include <vector>

namespace FoodSpoil
{
	namespace
	{
		// -------------------------------------------------------------------
		// Telling the Pip-Boy
		// -------------------------------------------------------------------

		// Picks the 1 stack a_head.
		class HeadStack final :
			public RE::BGSInventoryItem::StackDataCompareFunctor
		{
		public:
			explicit HeadStack(const RE::BGSInventoryItem::Stack* a_head) noexcept :
				head(a_head)
			{}

			bool CompareData(const RE::BGSInventoryItem::Stack& a_stack) override { return &a_stack == head; }

		private:
			const RE::BGSInventoryItem::Stack* head;
		};

		// Picks the 1st stack with a stamp.
		class StampedStack final :
			public RE::BGSInventoryItem::StackDataCompareFunctor
		{
		public:
			bool CompareData(const RE::BGSInventoryItem::Stack& a_stack) override { return StampOf(a_stack.extra.get()).has_value(); }
		};

		// Writes nothing, to the whole stack.
		class WriteNothing final :
			public RE::BGSInventoryItem::StackDataWriteFunctor
		{
		public:
			WriteNothing() noexcept { shouldSplitStacks = false; }

			void WriteDataImpl(RE::TESBoundObject&, RE::BGSInventoryItem::Stack&) override {}
		};

		// The Pip-Boy listed a_item's rows when AddStack added to it, by each
		// stack's place in the chain, and a stack moved since. So the player's
		// item is announced again the way the engine announces its own
		// writes, through FindAndWriteStackData on the head with nothing to
		// write. Its merge leaves the head first, since food is never in hand.
		void Announce(const RE::BGSInventoryList& a_list, RE::BGSInventoryItem& a_item)
		{
			if (a_list.owner != RE::ObjectRefHandle{ RE::PlayerCharacter::GetPlayerHandle() }) {
				return;
			}
			HeadStack    head{ a_item.stackData.get() };
			WriteNothing nothing;
			a_item.FindAndWriteStackData(head, nothing, false, a_list.owner);
		}
	}

	void Relist(RE::TESObjectREFR& a_player, RE::TESBoundObject& a_food)
	{
		StampedStack stamped;
		WriteNothing nothing;
		a_player.FindAndWriteStackDataForInventoryItem(&a_food, stamped, nothing);
	}

	// -------------------------------------------------------------------
	// The order
	// -------------------------------------------------------------------

	bool OrderStacks(RE::BGSInventoryItem& a_item)
	{
		// The chain should read: every stamped stack, earliest day first,
		// then the stacks with no stamp in the order they had. Spoiled
		// stacks have no stamp and keep their order, since the Pip-Boy lists
		// them apart. 1 walk tells whether the chain is in that order
		// already, the common case, which then costs nothing more. A sorted
		// chain stays sorted when a stack is eaten, sold or dropped.
		auto                 sorted = true;
		auto                 unstamped = false;
		std::optional<float> previous;
		for (auto* stack = a_item.stackData.get(); stack && sorted; stack = stack->nextStack.get()) {
			const auto start = StampOf(stack->extra.get());
			if (!start) {
				unstamped = true;
				continue;
			}
			sorted = !unstamped && (!previous || *previous <= *start);
			previous = start;
		}
		if (sorted) {
			return false;
		}

		// The chain linked anew in that order. It is what moving each stamped
		// stack to the front in turn, the latest day first, would give, and
		// equal days keep their order. Every stack is held here in between,
		// so none is freed when the link to it is written over.
		struct Link
		{
			RE::BSTSmartPointer<RE::BGSInventoryItem::Stack> stack;
			std::optional<float>                             start;
		};
		std::vector<Link> chain;
		for (auto* stack = a_item.stackData.get(); stack; stack = stack->nextStack.get()) {
			chain.push_back(Link{ RE::BSTSmartPointer<RE::BGSInventoryItem::Stack>{ stack }, StampOf(stack->extra.get()) });
		}
		std::ranges::stable_sort(chain, [](const Link& a_lhs, const Link& a_rhs) { return a_lhs.start && (!a_rhs.start || *a_lhs.start < *a_rhs.start); });
		// Linked from the back, so the chain always has an end in between.
		chain.back().stack->nextStack.reset();
		for (std::size_t i = chain.size() - 1; i-- > 0;) {
			chain[i].stack->nextStack = chain[i + 1].stack;
		}
		a_item.stackData = chain.front().stack;
		return true;
	}

	void Order(RE::BGSInventoryList& a_list, const RE::TESBoundObject& a_object)
	{
		for (auto& item : a_list.data) {
			if (item.object != &a_object) {
				continue;
			}
			// Vanilla puts a picked up item's name tag on its stack during
			// the add, after the door, see NameTag.cpp.
			const auto owner = a_list.owner.get();
			auto       untagged = false;
			for (auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
				if (stack->extra && DropPlainName(*stack->extra, a_object, stack->count, hxef::Forms::IdOf(owner.get()), "after it arrived")) {
					untagged = true;
				}
			}
			if (OrderStacks(item) || untagged) {
				Announce(a_list, item);
			}
			return;
		}
	}
}
