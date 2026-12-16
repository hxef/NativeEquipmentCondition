#include "Gameplay/FoodSpoil/Food.h"

#include "Core/OtherSide.h"
#include "Core/ScriptEvents.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/FoodSpoil/Kinds.h"
#include "Gameplay/FoodSpoil/Stamp.h"
#include "hxef/Events.h"
#include "hxef/Forms.h"
#include "hxef/Hash.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <format>
#include <functional>
#include <iterator>
#include <mutex>
#include <optional>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

namespace FoodSpoil
{
	namespace
	{
		// -------------------------------------------------------------------
		// Turning food spoiled
		// -------------------------------------------------------------------

		// Picks a stack whose time ran out, read at the fridge speed in a
		// fridge.
		class RanOutStack final :
			public RE::BGSInventoryItem::StackDataCompareFunctor
		{
		public:
			RanOutStack(Kind a_kind, float a_today, bool a_fridge) noexcept :
				kind(a_kind),
				today(a_today),
				fridge(a_fridge)
			{}

			bool CompareData(const RE::BGSInventoryItem::Stack& a_stack) override
			{
				auto* extra = a_stack.extra.get();
				return StampOf(extra) && FreshnessIn(kind, extra, fridge, today) <= 0.0F;
			}

		private:
			Kind  kind;
			float today;
			bool  fridge;
		};

		// Turns the whole stack it is handed spoiled, never 1 piece split off.
		class SpoilStack final :
			public RE::BGSInventoryItem::StackDataWriteFunctor
		{
		public:
			SpoilStack() noexcept { shouldSplitStacks = false; }

			void WriteDataImpl(RE::TESBoundObject&, RE::BGSInventoryItem::Stack& a_stack) override
			{
				if (a_stack.extra) {
					Spoil(*a_stack.extra);
					pieces += a_stack.count;
				}
			}

			std::uint32_t pieces{ 0 };
		};

		// The foods in a_ref's inventory with stacks whose time ran out, and
		// how many such stacks each has.
		std::vector<std::pair<RE::TESBoundObject*, std::size_t>> RanOut(RE::TESObjectREFR& a_ref, float a_today, bool a_fridge)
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
				RanOutStack ranOut{ KindOf(*item.object), a_today, a_fridge };
				std::size_t stacks = 0;
				for (const auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
					if (ranOut.CompareData(*stack)) {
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

	std::vector<RE::TESBoundObject*> SweepRanOut(RE::TESObjectREFR& a_ref, float a_today)
	{
		std::vector<RE::TESBoundObject*> written;
		const auto                       fridge = IsFridgeRef(&a_ref);
		for (const auto& [object, stacks] : RanOut(a_ref, a_today, fridge)) {
			RanOutStack ranOut{ KindOf(*object), a_today, fridge };
			for (std::size_t i = 0; i < stacks; i++) {
				SpoilStack spoil;
				a_ref.FindAndWriteStackDataForInventoryItem(object, ranOut, spoil);
				if (spoil.pieces == 0) {
					break;
				}
				if (i == 0) {
					written.push_back(object);
				}
				ScriptEvents::Spoiled(&a_ref, *object, spoil.pieces);
				Trace::Line("food", "{:s} x{:d} spoiled in the inventory of [{:08X}]",
					Trace::Form{ object }, spoil.pieces, a_ref.formID);
			}
		}
		return written;
	}

	namespace
	{
		// -------------------------------------------------------------------
		// What the fresh stamped stacks of a food carry, for the trace log
		// -------------------------------------------------------------------

		// The extra data types vanilla's inventory menus compare. The Pip-Boy
		// and the trade and container screens list 2 stacks that differ in
		// none of them as 1.
		constexpr std::array<std::uint8_t, 10> MENU_TYPES{ 0x25, 0x28, 0x35, 0x3D, 0x3E, 0x46, 0x99, 0x9B, 0xBA, 0xC9 };

		// What a stack's display name data, type 0x99, holds: the name it
		// shows and the message and quest behind it, 0 for none. instance is
		// the quest's, -1 for none and -2 for a name the player typed.
		// Vanilla's menus compare only the name.
		struct NamePicture
		{
			std::string   name;
			RE::TESFormID message{ 0 };
			RE::TESFormID quest{ 0 };
			std::int32_t  instance{ 0 };
		};

		// 1 fresh stamped stack, as plain values read under the inventory
		// lock.
		struct StackPicture
		{
			std::size_t                index{ 0 };  // its place in the food's chain, from 0
			std::uint32_t              count{ 0 };
			float                      day{ 0.0F };
			std::optional<float>       health;
			std::uint16_t              flags{ 0 };
			bool                       hasList{ false };
			std::vector<std::uint8_t>  types;  // in the order the list chains them
			std::optional<NamePicture> name;   // only with type 0x99
			// Whether vanilla's menu test finds it the same as the food's
			// first fresh stamped stack. Nothing for that first.
			std::optional<bool> joinsFirst;
		};

		// A food's fresh stamped stacks, any number of them.
		struct FoodPicture
		{
			RE::TESBoundObject*       food{ nullptr };
			std::size_t               chain{ 0 };  // its stacks in all, spoiled ones too
			std::vector<StackPicture> stacks;
		};

		// The hash of the stacks each food was last printed with, so a food
		// is printed again only once they change. Emptied on every load.
		std::mutex                                     g_tracedLock;
		std::unordered_map<RE::TESFormID, std::size_t> g_traced;

		// The types on a_extra in chain order, its health if it has one, and
		// its display name data if it has some. BaseExtraList keeps its
		// first entry private as its 1st member, so it is read through the
		// list's address. Read under the list's own lock, the one GetByType
		// takes.
		void ReadExtras(const RE::ExtraDataList& a_extra, StackPicture& a_stack)
		{
			static_assert(std::is_standard_layout_v<RE::BaseExtraList>);
			const RE::BSAutoReadLock l(a_extra.extraRWLock);
			const auto*              entry = *reinterpret_cast<RE::BSExtraData* const*>(&a_extra.extraData);
			// A list holds each type once at most, so a longer walk is a
			// broken chain.
			constexpr auto MOST = static_cast<std::size_t>(std::to_underlying(RE::EXTRA_DATA_TYPE::kTotal));
			for (std::size_t i = 0; entry && i < MOST; i++, entry = entry->next) {
				const auto type = entry->GetExtraType();
				a_stack.types.push_back(static_cast<std::uint8_t>(type));
				if (type == RE::EXTRA_DATA_TYPE::kHealth) {
					a_stack.health = static_cast<const RE::ExtraHealth*>(entry)->health;
				} else if (type == RE::EXTRA_DATA_TYPE::kTextDisplayData) {
					// The same fields on OG and AE, as vanilla's name getter
					// reads them on both.
					const auto* text = static_cast<const RE::ExtraTextDisplayData*>(entry);
					a_stack.name = NamePicture{ std::string{ text->displayName.c_str() }, hxef::Forms::IdOf(text->displayNameText), hxef::Forms::IdOf(text->ownerQuest),
						text->ownerInstance.underlying() };
				}
			}
		}

		// a_item's fresh stamped stacks, none or many.
		FoodPicture PictureOf(const RE::BGSInventoryItem& a_item)
		{
			FoodPicture              picture;
			const RE::ExtraDataList* firstList = nullptr;
			picture.food = a_item.object;
			for (const auto* stack = a_item.stackData.get(); stack; stack = stack->nextStack.get(), picture.chain++) {
				const auto* extra = stack->extra.get();
				const auto  day = StampOf(extra);
				if (!day) {
					continue;
				}
				StackPicture read;
				read.index = picture.chain;
				read.count = stack->count;
				read.day = *day;
				read.flags = stack->flags.underlying();
				read.hasList = extra != nullptr;
				if (extra) {
					ReadExtras(*extra, read);
				}
				// Spoiled food loses its stamp, so this only guards.
				if (read.health && *read.health >= 0.0F && *read.health <= SPOILED_HEALTH) {
					continue;
				}
				// Vanilla's own test, the one its menus ask before they list
				// 2 stacks as 1. It answers true when the 2 lists differ.
				if (!firstList) {
					firstList = extra;
				} else if (extra) {
					read.joinsFirst = !extra->CompareListForUI(firstList);
				}
				picture.stacks.push_back(std::move(read));
			}
			return picture;
		}

		std::size_t HashOf(const FoodPicture& a_picture)
		{
			// FNV-1a over the plain values, each mixed in whole.
			std::uint64_t hash = hxef::Hash::FNV_START;
			const auto    mix = [&hash](std::uint64_t a_value) { hash = hxef::Hash::Mix(a_value, hash); };
			mix(a_picture.chain);
			for (const auto& stack : a_picture.stacks) {
				mix(stack.index);
				mix(stack.count);
				mix(std::bit_cast<std::uint32_t>(stack.day));
				mix(stack.health ? (1ULL << 32) | std::bit_cast<std::uint32_t>(*stack.health) : 0);
				mix(stack.flags);
				mix(stack.hasList);
				mix(stack.types.size());
				for (const auto type : stack.types) {
					mix(type);
				}
				if (stack.name) {
					mix(std::hash<std::string>{}(stack.name->name));
					mix(stack.name->message);
					mix(stack.name->quest);
					mix(std::bit_cast<std::uint32_t>(stack.name->instance));
				}
				mix(stack.joinsFirst ? 1ULL + static_cast<std::uint64_t>(*stack.joinsFirst) : 0);
			}
			return static_cast<std::size_t>(hash);
		}

		// The menu types only 1 of a_stack and a_first carries, as
		// "0x25 only on this one", and "0x99 differs in name" when both
		// carry display name data with another name. Else "none".
		std::string MenuTypesApart(const StackPicture& a_stack, const StackPicture& a_first)
		{
			std::string text;
			for (const auto type : MENU_TYPES) {
				const bool here = std::ranges::contains(a_stack.types, type);
				const bool there = std::ranges::contains(a_first.types, type);
				if (here != there) {
					std::format_to(std::back_inserter(text), "{:s}0x{:02X} only on {:s}", text.empty() ? "" : ", ", type,
						here ? "this one" : "the first");
				}
			}
			if (a_stack.name && a_first.name && a_stack.name->name != a_first.name->name) {
				std::format_to(std::back_inserter(text), "{:s}0x99 differs in name", text.empty() ? "" : ", ");
			}
			return text.empty() ? "none" : text;
		}

		// a_id as [0001ABCD], or "none" for 0.
		std::string IdText(RE::TESFormID a_id)
		{
			return a_id ? std::format("[{:08X}]", a_id) : std::string{ "none" };
		}

		// Prints a_picture, a food with 2 or more fresh stamped stacks, into
		// the food trace log, unless it was printed just like this before.
		void TraceStacks(const FoodPicture& a_picture)
		{
			const auto& food = *a_picture.food;
			const auto  hash = HashOf(a_picture);
			{
				const std::scoped_lock l{ g_tracedLock };
				const auto [it, added] = g_traced.try_emplace(food.formID, hash);
				if (!added) {
					if (it->second == hash) {
						return;
					}
					it->second = hash;
				}
			}
			Trace::Line("food", "{:s} has {:d} fresh stamped stacks, {:d} stacks in all", Trace::Form{ &food }, a_picture.stacks.size(), a_picture.chain);
			const auto& first = a_picture.stacks.front();
			for (const auto& stack : a_picture.stacks) {
				std::string extras;
				for (const auto type : stack.types) {
					std::format_to(std::back_inserter(extras), "{:s}0x{:02X}", extras.empty() ? "" : " ", type);
				}
				if (!stack.hasList) {
					extras = "no extra list";
				} else if (extras.empty()) {
					extras = "an empty extra list";
				}
				if (stack.name) {
					std::format_to(std::back_inserter(extras), ", name \"{:s}\" message {:s} quest {:s} instance {:d}", stack.name->name,
						IdText(stack.name->message), IdText(stack.name->quest), stack.name->instance);
				}
				const auto health = stack.health ? std::format("{:.4f}", *stack.health) : std::string{ "none" };
				std::string apart;
				if (&stack != &first) {
					apart = std::format(", menu types apart from stack {0:d}: {1:s}, vanilla's menu test finds it {2:s} stack {0:d}", first.index,
						MenuTypesApart(stack, first), stack.joinsFirst.value_or(false) ? "the same as" : "different from");
				}
				Trace::Line("food", "  stack {:d} x{:d} day {:.3f} health {:s} flags 0x{:04X} extra {:s}{:s}", stack.index, stack.count,
					stack.day, health, stack.flags, extras, apart);
			}
		}

		// Prints the foods in a_pictures with 2 or more fresh stamped stacks,
		// and says when a food printed before has fewer now, so an eaten
		// piece can be told from a second stack in the Pip-Boy. a_pictures
		// holds every food in the inventory, so a food not in it has none.
		void TraceFoods(const std::vector<FoodPicture>& a_pictures)
		{
			for (const auto& picture : a_pictures) {
				if (picture.stacks.size() >= 2) {
					TraceStacks(picture);
				}
			}
			// Each food printed before with fewer now, and how many it has.
			// Forgotten, so it prints in full once it has 2 again.
			std::vector<std::pair<RE::TESFormID, std::size_t>> fewer;
			{
				const std::scoped_lock l{ g_tracedLock };
				std::erase_if(g_traced, [&](const auto& a_traced) {
					const auto it = std::ranges::find(a_pictures, a_traced.first, [](const FoodPicture& a_picture) { return a_picture.food->formID; });
					const auto left = it != a_pictures.end() ? it->stacks.size() : std::size_t{ 0 };
					if (left >= 2) {
						return false;
					}
					fewer.emplace_back(a_traced.first, left);
					return true;
				});
			}
			for (const auto& [id, left] : fewer) {
				const auto* food = RE::TESForm::GetFormByID(id);
				Trace::Line("food", "{:s} [{:08X}] now has {:d} fresh stamped {:s}", food ? RE::TESFullName::GetFullName(*food) : "?"sv, id, left,
					left == 1 ? "stack" : "stacks");
			}
		}

		// The Pip-Boy keeps the player's rows built at all times, so a fresh
		// food's row keeps the CND it had when it was last listed. As the
		// Pip-Boy opens, each food with a stamped stack is listed again,
		// except a_listed, which the sweep wrote or SyncLines had listed
		// again already.
		void Refresh(RE::TESObjectREFR& a_player, const std::vector<RE::TESBoundObject*>& a_listed)
		{
			std::vector<RE::TESBoundObject*> stamped;
			std::vector<FoodPicture>         pictures;
			const auto                       tracing = Trace::IsOpen();
			if (auto* inv = a_player.inventoryList) {
				const RE::BSAutoReadLock l(inv->rwLock);
				for (auto& item : inv->data) {
					if (!item.object || !Spoils(*item.object)) {
						continue;
					}
					// Read before the test below, so the foods the sweep
					// wrote are printed too.
					if (tracing) {
						pictures.push_back(PictureOf(item));
					}
					if (std::ranges::find(a_listed, item.object) != a_listed.end()) {
						continue;
					}
					for (const auto* stack = item.stackData.get(); stack; stack = stack->nextStack.get()) {
						if (StampOf(stack->extra.get())) {
							stamped.push_back(item.object);
							break;
						}
					}
				}
			}
			// Printed once the lock is let go.
			if (tracing) {
				TraceFoods(pictures);
			}
			for (auto* food : stamped) {
				Relist(a_player, *food);
			}
		}

		// -------------------------------------------------------------------
		// The menus that list food
		// -------------------------------------------------------------------

		enum class Screen
		{
			kPipboy,
			kContainer,
			kBarter,
		};

		// The inventory a_screen lists beside the player's, if any: the
		// container, or the trader's purse, where a sale lands.
		RE::NiPointer<RE::TESObjectREFR> OtherSideOf(Screen a_screen)
		{
			if (a_screen == Screen::kContainer) {
				return OtherSide::Container();
			}
			if (a_screen == Screen::kBarter) {
				return OtherSide::TraderPurse();
			}
			return {};
		}

		// The trader a_screen lists goods from besides their chest, if any.
		// The purse is the chest then, and the trader's own food also needs
		// its lines.
		RE::NiPointer<RE::TESObjectREFR> TraderBesideChest(Screen a_screen)
		{
			const auto menu = a_screen == Screen::kBarter ? OtherSide::Barter() : Scaleform::Ptr<RE::BarterMenu>{};
			if (!menu || !menu->vendorChestRef.get()) {
				return {};
			}
			return menu->vendorActor.get();
		}

		// a_foods with each of a_more not in it yet.
		std::vector<RE::TESBoundObject*> Joined(std::vector<RE::TESBoundObject*> a_foods, const std::vector<RE::TESBoundObject*>& a_more)
		{
			for (auto* food : a_more) {
				if (std::ranges::find(a_foods, food) == a_foods.end()) {
					a_foods.push_back(food);
				}
			}
			return a_foods;
		}

		// The Pip-Boy lists an item again after each write, and Relist has it
		// list a food whose line health or order SyncLines changed. The
		// container and trade screens build their lists before this event and
		// not again after a write, so OtherSide::Relist has them build the
		// lines of what changed, a name tag taken off among them. While food spoiling or bNecOn is off nothing
		// is swept and SyncLines only takes line healths off.
		class MenuSink final :
			public RE::BSTEventSink<RE::MenuOpenCloseEvent>
		{
		public:
			F4_HEAP_REDEFINE_NEW(MenuSink);

		private:
			// Queued, since the game sends this while it works on its menus.
			RE::BSEventNotifyControl ProcessEvent(const RE::MenuOpenCloseEvent& a_event, RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
			{
				if (!a_event.opening) {
					return RE::BSEventNotifyControl::kContinue;
				}
				Screen screen;
				if (a_event.menuName == RE::PipboyMenu::MENU_NAME) {
					screen = Screen::kPipboy;
				} else if (a_event.menuName == RE::ContainerMenu::MENU_NAME) {
					screen = Screen::kContainer;
				} else if (a_event.menuName == RE::BarterMenu::MENU_NAME) {
					screen = Screen::kBarter;
				} else {
					return RE::BSEventNotifyControl::kContinue;
				}
				hxef::Events::Later([screen] {
					const auto today = Today();
					auto*      player = RE::PlayerCharacter::GetSingleton();
					if (!today || !player) {
						return;
					}
					const auto                       on = Settings::NecOn() && Settings::bFoodSpoils.GetValue();
					std::vector<RE::TESBoundObject*> tidied;
					std::vector<RE::TESBoundObject*> swept;
					if (on) {
						tidied = TidyStacks(*player);
						swept = SweepRanOut(*player, *today);
					}
					const auto lined = SyncLines(*player, *today);
					for (auto* food : lined) {
						Relist(*player, *food);
					}
					const auto mine = Joined(Joined(tidied, swept), lined);
					if (screen == Screen::kPipboy) {
						if (on) {
							Refresh(*player, mine);
						}
					} else {
						auto theirs = false;
						if (const auto other = OtherSideOf(screen)) {
							if (on) {
								theirs = !TidyStacks(*other).empty();
								theirs = !SweepRanOut(*other, *today).empty() || theirs;
							}
							theirs = !SyncLines(*other, *today).empty() || theirs;
						}
						if (const auto trader = TraderBesideChest(screen)) {
							theirs = !SyncLines(*trader, *today).empty() || theirs;
						}
						OtherSide::Relist(mine, theirs);
					}
					ScriptEvents::KickIfWaiting();
				});
				return RE::BSEventNotifyControl::kContinue;
			}
		};
	}

	void ForgetStackTrace()
	{
		const std::scoped_lock l{ g_tracedLock };
		g_traced.clear();
	}

	void WatchMenus()
	{
		hxef::Events::WatchOnce<MenuSink>(RE::UI::GetSingleton());
	}
}
