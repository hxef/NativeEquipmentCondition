#pragma once

#include "Condition/Condition.h"
#include "Condition/WearList/WearList.h"

#include "hxef/Plugin.h"

#include <cstdint>
#include <optional>
#include <vector>

// Reading the condition of what an actor holds and has on, and writing to one
// copy of an item. Every reader walks the actor's inventory for the equipped
// copies of the items that take part, under the inventory read lock.
//
// The Try readers take the lock as a writer instead, for a caller that is not
// running where the engine's own reader does. Other game threads split, merge
// and free stacks while holding only the read lock, so a walk could land on a
// stack as it is freed. They never wait for the lock: F4SE holds its queue
// while a task runs, so a thread holding the lock and queueing a task would
// wait on this one and the game would freeze. A failed try keeps the caller's
// last value.
//
// Identical items share one stack with one extra data list, so 6 pistols picked
// up together are one stack, and a condition written to it would belong to all
// 6. So the writers ask the engine to split the stack the way it does for a
// fusion core's charge: one item goes into a stack of its own with a copy of
// the list and the equipped flags, and the rest keep the condition they had.
// The 2 stay apart, since the engine only merges stacks whose lists match.
//
// The copy takes the stack's unique ID with the list, see UniqueID.h, so a
// script's handle to the stack would then name 2 stacks. The writers keep it
// on the written copy alone, which a script's handle follows.
namespace Equipped
{
	// Any stack of the item: the all ones value the engine passes when it has
	// no particular stack in mind, which it reads as the equipped one where it
	// needs one.
	inline constexpr std::uint32_t ANY_STACK = static_cast<std::uint32_t>(-1);

	// The weapon the actor holds, or nothing when none takes part. Used by the
	// one bash path that names no weapon (WeaponEvents/Hits.cpp), the console
	// repair and TryHeldWeapon. The bash path reads an NPC with it as well,
	// under the read lock on the hit's own thread, as ArmorEvents reads the
	// target.
	// WearsOut keeps grenades and mines out, so a rifle wins over the grenades
	// carried beside it.
	RE::TESObjectWEAP* Weapon(RE::Actor* a_actor);

	// Whether the weapon the actor holds is on a list in NEC/Exclude, found by
	// the same walk with the kind's own rule. Its blows then keep the vanilla
	// damage, see EquippedHealthHk in Gameplay/HealthDamage/Combat.cpp.
	bool HoldsListed(RE::Actor* a_actor);

	// The health of the equipped weapon, MAX_HEALTH for one with no health yet,
	// as Worn loot switched off leaves it, or INVALID_HEALTH when the actor
	// holds none that takes part. a_weapon limits the search to that form, so a
	// grenade, a mine or a shot fired before a weapon swap does not take the
	// condition of whatever is in hand when it lands. a_effect limits it to the
	// copy that casts that object effect, since the cast that applies a shot's
	// effect to the target names no weapon. a_floor, when given, gets the
	// share of damage a file in NEC/Wear says that copy keeps at 0
	// condition, or nothing, read in the same walk, see WearList.h.
	float WeaponHealth(RE::Actor* a_actor, const RE::TESForm* a_weapon = nullptr,
		const RE::EnchantmentItem* a_effect = nullptr, std::optional<WearList::Set>* a_floor = nullptr);

	// WeaponHealth for a caller outside the engine's own code path, a task on
	// F4SE's queue or an NPC's shot or hit. Nothing while the inventory is
	// busy.
	std::optional<float> TryWeaponHealth(RE::Actor* a_actor, const RE::TESForm* a_weapon = nullptr);

	// The weapon an actor holds that takes part and its health, as Weapon and
	// WeaponHealth read them: no weapon and INVALID_HEALTH for none.
	struct HeldWeapon
	{
		RE::TESObjectWEAP* weapon{ nullptr };
		float              health{ Condition::INVALID_HEALTH };
	};

	// HeldWeapon for a caller outside the engine's own code path, see
	// TryWeaponHealth. Nothing while the inventory is busy.
	std::optional<HeldWeapon> TryHeldWeapon(RE::Actor* a_actor);

	// A piece of armor an actor has on or carries.
	struct ArmorPiece
	{
		RE::TESObjectARMO* armor{ nullptr };

		// Its health, or INVALID_HEALTH for a piece nothing has written to,
		// which counts as new.
		float health{ Condition::INVALID_HEALTH };

		// The biped slots the piece fills, bit 0 for slot 30, the helmet, bit
		// 11 for the torso, 12 and 13 the arms, 14 and 15 the legs. Read from
		// the record, since a mod never moves a piece to another limb.
		std::uint32_t slots{ 0 };

		// Whether the piece is the wearer's own from the editor, see Issued.
		bool issued{ false };

		// How many copies its stack holds.
		std::uint32_t count{ 1 };
	};

	// Every piece of armor the actor has on that takes part, in inventory
	// order. Empty for an actor with none, and for an actor in power armor,
	// whose pieces are the engine's.
	std::vector<ArmorPiece> ArmorPieces(RE::Actor* a_actor);

	// Every stack of armor the actor carries, on or not, that takes no part but
	// still holds a health, which an older NEC wrote before such gear was left
	// out, in inventory order. One at 0 cannot go back on, so carried ones
	// count too, also while the actor is in power armor. Power armor pieces
	// and listed ones never count, since their health stays vanilla or is
	// another mod's, and nor does apparel the plain apparel switch keeps out,
	// which keeps its health for when the switch goes off. For the console
	// repair, which takes that health off.
	std::vector<ArmorPiece> LeftoverPieces(RE::Actor* a_actor);

	// ArmorPieces for a caller outside the engine's own code path, see
	// TryWeaponHealth. Nothing while the inventory is busy.
	std::optional<std::vector<ArmorPiece>> TryArmorPieces(RE::Actor* a_actor);

	// Whether this copy of an item is the holder's own from the editor, from
	// their outfit or a plain or leveled line of their record's inventory, a
	// template's lines included. A copy handed to them never is, even one of
	// the same kind. Read under the inventory lock.
	bool Issued(const RE::Actor& a_holder, const RE::TESBoundObject& a_object, const RE::ExtraDataList* a_extra);

	// Picks the equipped stack out of the ones the engine walks, for a writer.
	// A stack with no extra data list is skipped: the engine's split locks the
	// list it copies from without checking there is one, and would crash. Such
	// a stack has no health to write to anyway. Only the first equipped stack
	// counts, so a writer that turns it down picks none, even where one of the
	// vanilla splits left the equipped flags on 2 stacks.
	class EquippedStack final :
		public RE::BGSInventoryItem::StackDataCompareFunctor
	{
	public:
		bool CompareData(const RE::BGSInventoryItem::Stack& a_stack) override;

		// How many items the first equipped stack held, before the engine
		// splits it, and 0 until one is seen.
		std::uint32_t count{ 0 };
	};

	// Picks the stack whose list is a_extra, as the fork's
	// CheckExtraDataFunctor compares, from a list kept since an earlier look.
	// A stack's number moves when a stack before it goes, and its list never
	// does.
	class ListStack final :
		public RE::BGSInventoryItem::StackDataCompareFunctor
	{
	public:
		explicit ListStack(const RE::ExtraDataList* a_extra) noexcept :
			extra(a_extra)
		{}

		bool CompareData(const RE::BGSInventoryItem::Stack& a_stack) override { return a_stack.extra.get() == extra; }

	private:
		const RE::ExtraDataList* extra;
	};

	// Wears down the 1 stack the engine hands it by amount, and remembers
	// whether the health moved and whether that broke the item. The writer's
	// compare functor sets amount on the stack it picks, and picks none when
	// nothing comes off, see Condition::Lowers. A split hands this a copy of
	// that stack's list, so the amount holds for the copy too. The engine has
	// already split the stack if it held more than 1 item, see WriteStack, so
	// the item in use and the item that wears stay the same one.
	class WearStack final :
		public RE::BGSInventoryItem::StackDataWriteFunctor
	{
	public:
		WearStack(const char* a_source, float a_scale, bool a_theirs) noexcept :
			source(a_source),
			scale(a_scale),
			theirs(a_theirs)
		{}

		void WriteDataImpl(RE::TESBoundObject& a_object, RE::BGSInventoryItem::Stack& a_stack) override;

		const char* source;
		float       scale;
		bool        theirs;
		float       amount{ 0.0F };
		bool        moved{ false };
		bool        broke{ false };
	};

	// What WriteStack wrote.
	struct Written
	{
		// The list of the stack a_write was handed, the split off copy after a
		// split. Null when a_find picked no stack. Good only while the caller
		// holds the inventory lock, so it is never kept.
		const RE::ExtraDataList* list{ nullptr };
		// The same list, held, so its address names no other list while an
		// event about the write waits, see ScriptEvents.h. Let go with the
		// lock held or not: the stack still holds the list then, unless the
		// engine merged the copy back and the list is nobody else's.
		RE::BSTSmartPointer<RE::ExtraDataList> held;

		// The health before and after, as HealthOf reads it.
		float before{ Condition::INVALID_HEALTH };
		float after{ Condition::INVALID_HEALTH };

		// How many copies the picked stack held before the split.
		std::uint32_t count{ 0 };

		bool split{ false };

		// Whether the copy left behind lost the unique ID it shared with the
		// written one.
		bool cleared{ false };

		// Whether the written stack is equipped.
		bool equipped{ false };
	};

	// Runs a_write on the one stack of a_object in a_owner's inventory that
	// a_find picks, and on one copy of it alone, see above. The engine finds
	// the entry, asks a_find which stack, splits off one copy with the equipped
	// flags when the stack holds more, hands the copy to a_write, merges what
	// became identical and tells the game the inventory changed, all under the
	// inventory lock the engine takes as a reader. A caller may already hold
	// it as a writer, see Copy.h. When a_find picks no stack, nothing is
	// written and the game is told nothing.
	Written WriteStack(RE::TESObjectREFR& a_owner, RE::TESBoundObject& a_object,
		RE::BGSInventoryItem::StackDataCompareFunctor& a_find, RE::BGSInventoryItem::StackDataWriteFunctor& a_write);
}
