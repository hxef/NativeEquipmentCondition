#include "Gameplay/FoodSpoil/FoodSpoil.h"

#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/Food.h"
#include "Gameplay/FoodSpoil/Stamp.h"

#include "hxef/Forms.h"
#include "hxef/Items.h"
#include "hxef/Patch/Patch.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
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
			if (!hxef::Items::PlayersList(&a_list)) {
				return;
			}
			HeadStack    head{ a_item.stackData.get() };
			WriteNothing nothing;
			a_item.FindAndWriteStackData(head, nothing, false, a_list.owner);
		}

		// -------------------------------------------------------------------
		// A container's take and store
		// -------------------------------------------------------------------

		// The 1 call in the container menu's transfer, which runs for a take
		// or a store of a line and for Take All, that lists the line's stacks
		// for the removal. Vanilla lists them back to front, an equipped stack
		// last, and the removal moves them from the front, so a take or store
		// of fewer than all pieces moves the line's last stack while the line
		// shows its first. The barter menu moves the first and is left alone.
		// Both functions are read in the game and named by NEC, so their IDs
		// live here: the transfer is AE 2248607 and OG 552046, what it calls
		// AE 2248627 and OG 1267528. OG's callee has a 2nd caller, so only
		// this call is wrapped, never the function.
		constexpr hxef::Patch::CallSite TRANSFER_SITE{ hxef::Patch::AE{ 2248607, 0x3DF }, hxef::Patch::OG{ 552046, 0x3D8 }, "food take order" };
		constexpr RE::RuntimeID         LINE_STACKS{ 2248627, 1267528 };

		// The removal's list of stacks, chain indexes in the order the
		// removal moves them. It is RemoveItemData's own member.
		using RemovalList = decltype(RE::TESObjectREFR::RemoveItemData::stackData);

		// What the transfer hands its callee as the 2nd argument, read in the
		// game, the same on AE and OG. CommonLibF4 has no type for this
		// closure, so only the pointer to the removal's list is read: the 7th
		// pointer of the removal's own closure, its 4th pointer.
		struct TransferArgs
		{
			const void*        line;
			const void*        matched;
			const void*        index;
			const void* const* removal;
		};
		constexpr std::size_t REMOVAL_LIST_SLOT = 6;

		using LineStacks_t = std::uintptr_t(RE::BGSInventoryItem*, const TransferArgs*, std::uintptr_t, std::uintptr_t);
		hxef::Patch::Link<LineStacks_t> g_lineStacksLink;

		// Lists the stacks as vanilla does, then turns the list round for
		// food that spoils, so the removal starts at the stack the line shows
		// and goes on in the chain's order. Food is never equipped, so no
		// stack has to stay last. Only rcx and rdx are read: the 2 other
		// registers and the result pass through as they came, so vanilla
		// gets exactly what it had. Vanilla walked this chain on this thread a
		// moment ago and the container menu pauses the game, so the chain is
		// read as it is and only the list is written.
		std::uintptr_t LineStacksHk(RE::BGSInventoryItem* a_item, const TransferArgs* a_args, std::uintptr_t a_r8, std::uintptr_t a_r9)
		{
			const auto result = g_lineStacksLink(a_item, a_args, a_r8, a_r9);
			if (!g_lineStacksLink.Live() || !Settings::bFoodSpoils.GetValue() || !a_item || !a_item->object ||
				!a_item->object->Is(RE::ENUM_FORM_ID::kALCH) || !a_args || !a_args->removal) {
				return result;
			}
			auto* list = static_cast<RemovalList*>(const_cast<void*>(a_args->removal[REMOVAL_LIST_SLOT]));
			if (!list || list->size() < 2 || !HasStamp(*a_item)) {
				return result;
			}
			std::reverse(list->begin(), list->end());
			Trace::Line("food", "{:s}: a container moves its {:d} listed stacks from the one its line shows", Trace::Form{ a_item->object },
				list->size());
			return result;
		}
	}

	void InstallTakeOrder(Part a_group)
	{
		hxef::Patch::PatchCall(TRANSFER_SITE, LINE_STACKS, reinterpret_cast<std::uintptr_t>(&LineStacksHk), g_lineStacksLink, a_group);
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

	bool OrderStacks(RE::BGSInventoryItem& a_item, Settings::FoodStacks a_order)
	{
		// The chain should read: every stamped stack, earliest day first or
		// latest day first at Freshest first, then the stacks with no stamp
		// in the order they had. Food that was never carried has no stamp and
		// reads 100, so at Freshest first it comes right after the stamped
		// stacks at 100 and before the rest. Spoiled stacks and found food
		// that waits with a freshness of its own have no stamp either and
		// stay last, since the Pip-Boy lists spoiled food apart. 1 walk tells
		// whether the chain is in that order already, the common case, which
		// then costs nothing more. A sorted chain stays sorted when a stack
		// is eaten, sold or dropped.
		const auto latestFirst = a_order == Settings::FoodStacks::kFreshestFirst;
		const auto today = latestFirst ? Today() : std::nullopt;
		// Bands in chain order: 0 stamped at 100, 1 never carried, 2 the
		// other stamped stacks, 3 the rest. Only Freshest first uses 0 and 1.
		const auto bandOf = [&](RE::BGSInventoryItem::Stack& a_stack, std::optional<float> a_start) {
			if (a_start) {
				return today && *a_start >= *today ? 0 : 2;
			}
			auto* extra = a_stack.extra.get();
			return latestFirst && !IsSpoiled(extra) && !StartOf(extra) ? 1 : 3;
		};
		const auto dayBefore = [latestFirst](float a_lhs, float a_rhs) { return latestFirst ? a_rhs < a_lhs : a_lhs < a_rhs; };
		const auto before = [&](int a_lhsBand, std::optional<float> a_lhs, int a_rhsBand, std::optional<float> a_rhs) {
			if (a_lhsBand != a_rhsBand) {
				return a_lhsBand < a_rhsBand;
			}
			return a_lhs && a_rhs && dayBefore(*a_lhs, *a_rhs);
		};
		auto                 sorted = true;
		auto                 previousBand = 0;
		std::optional<float> previous;
		for (auto* stack = a_item.stackData.get(); stack && sorted; stack = stack->nextStack.get()) {
			const auto start = StampOf(stack->extra.get());
			const auto band = bandOf(*stack, start);
			sorted = stack == a_item.stackData.get() || !before(band, start, previousBand, previous);
			previousBand = band;
			previous = start;
		}
		if (sorted) {
			return false;
		}

		// The chain linked anew in that order. It is what moving each stamped
		// stack to the front in turn, the last in that order first, would
		// give, and equal days keep their order. Every stack is held here in
		// between, so none is freed when the link to it is written over.
		struct Link
		{
			RE::BSTSmartPointer<RE::BGSInventoryItem::Stack> stack;
			std::optional<float>                             start;
			int                                              band = 0;
		};
		std::vector<Link> chain;
		for (auto* stack = a_item.stackData.get(); stack; stack = stack->nextStack.get()) {
			const auto start = StampOf(stack->extra.get());
			chain.push_back(Link{ RE::BSTSmartPointer<RE::BGSInventoryItem::Stack>{ stack }, start, bandOf(*stack, start) });
		}
		std::ranges::stable_sort(chain, [&](const Link& a_lhs, const Link& a_rhs) { return before(a_lhs.band, a_lhs.start, a_rhs.band, a_rhs.start); });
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
			if (OrderStacks(item, Settings::iFoodStacks.Form()) || untagged) {
				Announce(a_list, item);
			}
			return;
		}
	}
}
