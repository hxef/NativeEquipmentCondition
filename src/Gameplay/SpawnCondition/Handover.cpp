#include "Gameplay/SpawnCondition/Handover.h"

#include "Condition/Condition.h"
#include "Core/Parts.h"
#include "Core/Settings/Settings.h"
#include "Gameplay/SpawnCondition/Guards.h"
#include "Gameplay/SpawnCondition/Owners.h"
#include "Gameplay/SpawnCondition/Roll.h"
#include "Gameplay/SpawnCondition/Trace.h"

#include "hxef/Items.h"
#include "hxef/Patch/Patch.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>

namespace SpawnCondition
{
	namespace
	{
		// -------------------------------------------------------------------
		// The marks
		// -------------------------------------------------------------------

		// Each lives on the thread that raised it, for one call, so no lock is
		// needed and nothing outlives the call.
		thread_local const Handing* t_handing = nullptr;
		thread_local const Handing* t_source = nullptr;

		// Whether a_handing moves a_object into a_list.
		bool Moves(const Handing* a_handing, const RE::TESBoundObject* a_object, const RE::BGSInventoryList* a_list)
		{
			return a_handing && a_list && a_handing->object == a_object && a_handing->receiver->inventoryList == a_list;
		}
		thread_local bool           t_spawnContainer = false;
		thread_local bool           t_spawnDupe = false;

		// The item a station is handing the player, so a stack of any other
		// form never matches.
		thread_local const RE::TESBoundObject* t_made = nullptr;

		// -------------------------------------------------------------------
		// The handover calls
		// -------------------------------------------------------------------

		// The 3 calls to TESObjectREFR::AddInventoryItem that move an item
		// that already exists. Each is a main place: another mod holding one
		// leaves all of Worn loot to it.
		//
		// The pickup is MoveRefIntoInventory, the road for an item lying in
		// the world. A pickup by anyone, a purchase off a counter, workshop
		// store, a script adding a reference, console AddToContainer and a
		// quest alias placed in an inventory all take it.
		//
		// The other 2 are the slot 0x7A body of a reference, and
		// TESObjectREFR::AddItemIfContainer, which the actor's slot 0x7A body,
		// the player's too, adds through. They are the receiving half of
		// RemoveItem with a target: trades, followers and looting a body.
		// Death items, a perk's Add Leveled List and harvesting a plant come
		// through with no old container, and those are births. RemoveItem's
		// own call goes through a register form hxef::Patch cannot patch, so
		// these 2 are patched instead. OG has no place of its own for the
		// slot 0x7A body, since its body calls the actor handover's function
		// there, so the actor handover site sees that road and the site is
		// left out.
		constexpr hxef::Patch::CallSite HANDOVER_SITES[] = {
			{ hxef::Patch::AE{ RE::ID::TESObjectREFR::MoveRefIntoInventory.ae(), 0x2E5 }, hxef::Patch::OG{ RE::ID::TESObjectREFR::MoveRefIntoInventory.og(), 0x30B }, "pickup" },
			{ hxef::Patch::AE{ 2201031, 0x2A3 }, hxef::Patch::NO_OG_COVERED, "handover" },
			{ hxef::Patch::AE{ 2200918, 0x06F }, hxef::Patch::OG{ 1129665, 0x06F }, "actor handover" },
		};

		// The list goes by value. AddInventoryItem releases the copy it is
		// handed and its caller takes a reference for it, so a hook declared
		// the same way hands a copy on and drops its own, which balances.
		using AddInventoryItem_t = void (*)(RE::TESObjectREFR*, RE::TESBoundObject*, RE::BSTSmartPointer<RE::ExtraDataList>,
			std::uint32_t, RE::TESObjectREFR*, const RE::INSTANCE_FILTER*, RE::TESObjectREFR*);
		std::array<hxef::Patch::Link<AddInventoryItem_t>, std::size(HANDOVER_SITES)> g_handoverLinks;

		// A world item the trade on this thread bought, and how many copies.
		struct Bought
		{
			RE::ObjectRefHandle world;
			std::uint32_t       count{ 0 };
		};

		// Only TradeDone empties it, and nothing calls that when the barter
		// trade's place is not patched, so it keeps at most BOUGHT_MAX items.
		// A later one keeps its roll.
		constexpr std::size_t            BOUGHT_MAX = 16;
		thread_local std::vector<Bought> t_bought;

		// A trader's loose item the player just bought, see LooseItem. While
		// the barter screen is open, the player picks up from the world only
		// by buying, short of a script. The purchase takes the item through
		// the pickup road and the game then deletes the world item. The roll
		// it took at the listing now belongs to the bought copy, so the world
		// item gets its mark back once the trade is done, see TradeDone, and
		// a respawn puts it back to roll again like any placed item. Until
		// then the roll stays, since a screen that lists the item 1 copy at a
		// time has the trade pick up the same world item once per copy.
		//
		// A persistent item hands over its own list, so a_handed is that list
		// and nothing is noted. A created item never respawns. A health the
		// item's plugin gave it is its own, and the game records no change
		// for it, while NEC records one before each mark and roll it writes
		// into a world item.
		void NoteBought(const RE::TESObjectREFR& a_receiver, const RE::ExtraDataList* a_handed, RE::TESObjectREFR* a_world,
			std::uint32_t a_count)
		{
			if (!a_world || !a_receiver.IsPlayerRef() || a_world->IsCreated() || !RE::TESDataHandler::GetBarterContainer()) {
				return;
			}
			auto*       extra = a_world->extraList.get();
			const auto* base = a_world->GetObjectReference();
			if (!extra || extra == a_handed || !base || !Condition::WearsOut(*base)) {
				return;
			}
			const auto  held = extra->GetHealthPerc();
			const auto* save = RE::BGSSaveLoadGame::GetSingleton();
			if (held < 0.0F || Condition::IsUnrolled(held) || !save ||
				!save->HasChangeFlags(a_world, RE::CHANGE_TYPES::kObjectExtraItemData)) {
				return;
			}
			const auto handle = a_world->GetHandle();
			for (auto& bought : t_bought) {
				if (bought.world == handle) {
					bought.count += a_count;
					return;
				}
			}
			if (t_bought.size() < BOUGHT_MAX) {
				t_bought.push_back({ handle, a_count });
			}
		}

		// Raises the mark the AddStack hook reads. The pickup is from the
		// world unless it moves an item placed to spawn inside a container,
		// see ScopedSpawnContainer. The other 2 count only with an old
		// container, which they also keep for food spoiling whatever Worn
		// loot and bNecOn say, so a fridge stamp turns back while off too.
		// The handed list is kept as a bare pointer for NoteBought, which
		// only compares it.
		template <std::size_t I>
		void HandoverHk(RE::TESObjectREFR* a_receiver, RE::TESBoundObject* a_object, RE::BSTSmartPointer<RE::ExtraDataList> a_extra,
			std::uint32_t a_count, RE::TESObjectREFR* a_oldContainer, const RE::INSTANCE_FILTER* a_filter, RE::TESObjectREFR* a_worldRef)
		{
			constexpr bool fromWorld = I == 0;
			const bool     marks = Settings::bSpawnCondition.GetValue() && g_handoverLinks[I].Live() &&
			                   (fromWorld ? !t_spawnContainer : a_oldContainer != nullptr);
			const auto*    handed = a_extra.get();
			const auto*    source = fromWorld ? nullptr : a_oldContainer;
			{
				const Handing handing{ a_object, a_receiver, source, fromWorld, fromWorld && a_worldRef ? a_worldRef->GetParentCell() : nullptr };
				const Scoped  mark{ t_handing, marks ? &handing : t_handing };
				const Scoped  from{ t_source, source && g_handoverLinks[I].Holds() ? &handing : t_source };
				g_handoverLinks[I](a_receiver, a_object, std::move(a_extra), a_count, a_oldContainer, a_filter, a_worldRef);
			}
			if (fromWorld && marks && a_receiver) {
				NoteBought(*a_receiver, handed, a_worldRef, a_count);
			}
		}

		// -------------------------------------------------------------------
		// SpawnDupe
		// -------------------------------------------------------------------

		// The console's SpawnDupe adds each stack of the character it copies
		// with that stack's own extra data list, so a write would reach the
		// character too. The command's other copy call cannot run and is left
		// alone. On OG the one place also carries that other copy.
		constexpr hxef::Patch::CallSite SPAWN_DUPE_SITE[] = {
			{ hxef::Patch::AE{ 2205763, 0x0D3 }, hxef::Patch::OG{ 1098931, 0x073 }, "spawndupe" },
		};

		std::array<hxef::Patch::Link<AddInventoryItem_t>, 1> g_spawnDupeLink;
		hxef::Patch::Held                                    g_spawnDupe;

		void SpawnDupeHk(RE::TESObjectREFR* a_receiver, RE::TESBoundObject* a_object, RE::BSTSmartPointer<RE::ExtraDataList> a_extra,
			std::uint32_t a_count, RE::TESObjectREFR* a_oldContainer, const RE::INSTANCE_FILTER* a_filter, RE::TESObjectREFR* a_worldRef)
		{
			const Scoped noWrite{ t_spawnDupe, t_spawnDupe || (Settings::bSpawnCondition.GetValue() && g_spawnDupe.Runs(g_spawnDupeLink[0])) };
			g_spawnDupeLink[0](a_receiver, a_object, std::move(a_extra), a_count, a_oldContainer, a_filter, a_worldRef);
		}

		// -------------------------------------------------------------------
		// Made at a bench
		// -------------------------------------------------------------------

		// The 1 call in CookingMenu::BuildConfirmed that hands the player what
		// a recipe makes. Every bench that makes an item through the game's
		// menu opens CookingMenu: a cooking or chemistry station, or a mod's
		// bench of that kind. The weapons, armor, power armor and robot benches
		// only fit mods in place and never add an item.
		constexpr hxef::Patch::CallSite MADE_SITE[] = {
			{ hxef::Patch::AE{ RE::ID::CookingMenu::BuildConfirmed.ae(), 0x09D }, hxef::Patch::OG{ RE::ID::CookingMenu::BuildConfirmed.og(), 0x09D }, "made at a bench" },
		};

		std::array<hxef::Patch::Link<AddInventoryItem_t>, 1> g_madeLink;

		// The made item's adds run inside this call on this thread, so the
		// mark covers them and nothing a cell loads on another thread. Like
		// the hooks above it marks only while Worn loot is on.
		void MadeHk(RE::TESObjectREFR* a_receiver, RE::TESBoundObject* a_object, RE::BSTSmartPointer<RE::ExtraDataList> a_extra,
			std::uint32_t a_count, RE::TESObjectREFR* a_oldContainer, const RE::INSTANCE_FILTER* a_filter, RE::TESObjectREFR* a_worldRef)
		{
			const Scoped made{ t_made, Settings::bSpawnCondition.GetValue() && g_madeLink[0].Live() ? a_object : t_made };
			g_madeLink[0](a_receiver, a_object, std::move(a_extra), a_count, a_oldContainer, a_filter, a_worldRef);
		}
	}

	// -------------------------------------------------------------------
	// What a handover writes
	// -------------------------------------------------------------------

	const Handing* HandingOver(const RE::TESBoundObject* a_object, const RE::BGSInventoryList* a_list)
	{
		const auto* handing = t_handing;
		return Moves(handing, a_object, a_list) ? handing : nullptr;
	}

	const RE::TESObjectREFR* HandedFrom(const RE::TESBoundObject* a_object, const RE::BGSInventoryList* a_list)
	{
		const auto* handing = t_source;
		return Moves(handing, a_object, a_list) ? handing->source : nullptr;
	}

	// Nothing here asks whether an item is older than the install. A stack
	// with no health is written full. A world item still marked as not rolled
	// gets its first roll when it is picked up from the world and goes to
	// full otherwise. A health of 0 or more is the item's own.
	std::optional<Aim> HandOver(RE::BGSInventoryList* a_list, RE::TESBoundObject* a_object, RE::BGSInventoryItem::Stack* a_stack,
		const Handing& a_handing)
	{
		if (!a_object || !a_stack) {
			return std::nullopt;
		}

		// A tin can only matters when it still carries the mark, from a world
		// item rerolled into something with no condition.
		const bool gear = Gear(*a_object);
		auto*      extra = a_stack->extra.get();
		if (!gear && !(extra && Condition::IsUnrolled(extra->GetHealthPerc()))) {
			return std::nullopt;
		}

		const auto name = NameOf(*a_object, "unnamed item");
		const auto id = a_object->formID;
		const auto count = a_stack->count;
		const auto  players = hxef::Items::PlayersList(a_list);
		const auto* restock = Restocking(a_list);
		const auto  listed = players || restock;
		OpenBlock(restock);

		// Gear that does not wear keeps whatever an older NEC left on it. The
		// mark comes off, so the item stacks with its copies again.
		if (const auto* why = gear ? Condition::WhyNoCondition(*a_object) : "not a weapon or armor") {
			if (extra && Condition::IsUnrolled(extra->GetHealthPerc())) {
				extra->SetHealthPerc(Condition::INVALID_HEALTH);
				Report(listed, "mark taken off at a handover", "{:<30s} [{:08X}] x{:<3d} mark taken off at a handover, {:s}",
					name, id, count, why);
			} else {
				Report(listed, why, "{:<30s} [{:08X}] x{:<3d} left alone, {:s}", name, id, count, why);
			}
			return std::nullopt;
		}

		if (!extra) {
			Report(listed, "with no extradata", "{:<30s} [{:08X}] x{:<3d} left alone, no extradata to write to", name, id, count);
			return std::nullopt;
		}

		// A script's gift to the player arrives new, as in Roll.
		const auto before = extra->GetHealthPerc();
		if (players && GiftFromScript(*extra)) {
			extra->SetHealthPerc(Condition::MAX_HEALTH);
			Report(listed, "a gift", "{:<30s} [{:08X}] x{:<3d} starts at {:.4f}, a gift, was {:.4f}",
				name, id, count, Condition::MAX_HEALTH, before);
			return std::nullopt;
		}

		// A world item's first holder rolls it with every rule of Roll, in
		// that holder's band.
		const auto unrolled = Condition::IsUnrolled(before);
		if (unrolled && a_handing.fromWorld) {
			Report(listed, "first owner of a world item", "{:<30s} [{:08X}] x{:<3d} first owner of a world item", name, id, count);
			return Roll(a_list, a_object, a_stack, a_handing.cell);
		}

		// Old loot, or a marked item that left the world while Worn loot was
		// off, goes to full in 1 write, so the stack is never split.
		if (before < 0.0F || unrolled) {
			extra->SetHealthPerc(Condition::MAX_HEALTH);
			Report(listed, "handed over new", "{:<30s} [{:08X}] x{:<3d} starts at {:.4f}, handed over new, was {:.4f}",
				name, id, count, Condition::MAX_HEALTH, before);
			return std::nullopt;
		}

		Report(listed, "already set", "{:<30s} [{:08X}] x{:<3d} left alone, already at {:.4f}", name, id, count, before);
		return std::nullopt;
	}

	// -------------------------------------------------------------------
	// Loose items a trade bought
	// -------------------------------------------------------------------

	// Marks the way Mark in World.cpp does. The world item is deleted by
	// now, and the game still records a change for one that is not created.
	void TradeDone(bool a_mark)
	{
		const auto bought = std::exchange(t_bought, {});
		if (!a_mark || !Settings::bSpawnCondition.GetValue()) {
			return;
		}
		for (const auto& [handle, count] : bought) {
			const auto  world = handle.get();
			auto*       extra = world ? world->extraList.get() : nullptr;
			const auto* base = world ? world->GetObjectReference() : nullptr;
			if (!extra || !base) {
				continue;
			}
			const auto held = extra->GetHealthPerc();
			if (held < 0.0F || Condition::IsUnrolled(held) || !world->AddChange(RE::CHANGE_TYPES::kObjectExtraItemData)) {
				continue;
			}
			extra->SetHealthPerc(Condition::UNROLLED);
			OpenBlock(nullptr);
			Report(true, "bought, marked again in the world", "{:<30s} [{:08X}] x{:<3d} bought, and the one in the world is marked again for its respawn",
				NameOf(*base, "unnamed item"), base->formID, count);
		}
	}

	// -------------------------------------------------------------------
	// The scopes, and the install
	// -------------------------------------------------------------------

	bool UnderSpawnDupe()
	{
		return t_spawnDupe;
	}

	bool MadeAtBench(const RE::TESBoundObject* a_object)
	{
		return a_object && t_made == a_object;
	}

	ScopedSpawnContainer::ScopedSpawnContainer() :
		_mark(t_spawnContainer, true)
	{}

	void InstallHandover()
	{
		const auto hooks = hxef::Patch::PerSite<std::size(HANDOVER_SITES)>([]<std::size_t I>() { return &HandoverHk<I>; });
		hxef::Patch::PatchAll(HANDOVER_SITES, RE::ID::TESObjectREFR::AddInventoryItem, hooks, g_handoverLinks,
			"Weapons and armor that change hands keep their condition, and loose loot rolls for its first holder");

		// Filed under Quest rewards arrive new and patched alone, so losing it
		// leaves the rest of Worn loot working. It has no piece of its own, so
		// only NEC.log tells of it. Patched before SpawnDupe's set opens, or it
		// would join that set.
		const auto madeHooks = hxef::Patch::PerSite<std::size(MADE_SITE)>([]<std::size_t I>() { return &MadeHk; });
		if (hxef::Patch::PatchAll(MADE_SITE, RE::ID::TESObjectREFR::AddInventoryItem, madeHooks, g_madeLink,
				"Weapons and armor made at a workbench arrive at full condition", Part::kGifts) == 0) {
			REX::WARN("Weapons and armor made at a workbench will be rolled like any other loot.");
		}

		const hxef::Patch::Together spawnDupe{ Part::kConsoleNew };
		const auto                dupeHooks = hxef::Patch::PerSite<std::size(SPAWN_DUPE_SITE)>([]<std::size_t I>() { return &SpawnDupeHk; });
		hxef::Patch::PatchAll(SPAWN_DUPE_SITE, RE::ID::TESObjectREFR::AddInventoryItem, dupeHooks, g_spawnDupeLink,
			"SpawnDupe's copies keep the condition of the character they copy");
		g_spawnDupe = spawnDupe.Set();
		if (!g_spawnDupe) {
			REX::WARN("Weapons and armor with no condition that SpawnDupe copies can roll, and the character they copy gets the same roll.");
		}
	}
}
