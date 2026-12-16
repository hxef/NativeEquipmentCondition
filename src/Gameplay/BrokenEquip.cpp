#include "Gameplay/BrokenEquip.h"

#include "Core/TraceLog/TraceLog.h"

#include "hxef/Patch/Patch.h"

#include <array>
#include <cstddef>
#include <optional>
#include <utility>

namespace BrokenEquip
{
	namespace
	{
		using Result = RE::ActorEquipManager::CanEquipResult;

		// The 2 calls to ActorEquipManager::CanEquip: the toggle's, before it
		// equips or takes off, and the container screen's, before it shows
		// its equip button.
		constexpr hxef::Patch::CallSite TOGGLE_SITE{ hxef::Patch::AE{ RE::ID::ActorEquipManager::ToggleEquipInventoryItem.ae(), 0x188 }, hxef::Patch::OG{ RE::ID::ActorEquipManager::ToggleEquipInventoryItem.og(), 0x17A }, "equip check" };
		constexpr hxef::Patch::CallSite BUTTON_SITE{ hxef::Patch::AE{ RE::ID::ContainerMenu::GetCanEquipItem.ae(), 0x19C }, hxef::Patch::OG{ RE::ID::ContainerMenu::GetCanEquipItem.og(), 0x1A1 }, "equip button" };

		// The toggle for each item the game took off for a while and now puts
		// back.
		constexpr hxef::Patch::CallSite PUT_BACK_SITE{ hxef::Patch::AE{ RE::ID::Actor::EquipShouldEquipItems.ae(), 0xDE }, hxef::Patch::OG{ RE::ID::Actor::EquipShouldEquipItems.og(), 0xDE }, "put back" };

		// The item the game is putting back, while it does. The question is
		// asked inside the toggle on the same thread, about the same handle.
		thread_local std::optional<std::uint32_t> t_puttingBack;

		// The equip pair.
		hxef::Patch::Held                                                      g_held;
		using CanEquip_t = Result (*)(RE::ActorEquipManager*, RE::Actor*, const std::uint32_t&, std::uint32_t);
		using Toggle_t = bool (*)(RE::ActorEquipManager*, RE::Actor*, const std::uint32_t&, std::uint32_t, const RE::BGSEquipSlot*, bool, bool);
		std::array<hxef::Patch::Link<CanEquip_t>, 2>                           g_canEquipLinks;
		hxef::Patch::Link<Toggle_t>                                            g_putBackLink;

		template <std::size_t I>
		Result CanEquipHk(RE::ActorEquipManager* a_manager, RE::Actor* a_actor, const std::uint32_t& a_handleID, std::uint32_t a_stackID)
		{
			const auto result = g_canEquipLinks[I](a_manager, a_actor, a_handleID, a_stackID);
			if (!g_held.Runs(g_canEquipLinks[I])) {
				return result;
			}

			// A yes, a locked item and the broken refusal are decided here.
			// Every other result refuses the item for its own reason and is
			// kept.
			if (result != Result::kSuccess && result != Result::kEquipStateLocked && result != Result::kItemBroken) {
				return result;
			}

			// The stack the question was about, found the way the game found
			// it.
			const auto* inventory = RE::BGSInventoryInterface::GetSingleton();
			const auto* item = inventory ? inventory->RequestInventoryItem(a_handleID) : nullptr;
			const auto* stack = item ? item->GetStackByID(a_stackID) : nullptr;
			if (!stack || !stack->extra || !stack->extra->IsItemBroken()) {
				return result;
			}

			// A broken item that is off stays off, locked or not. One that is
			// on, or being put back, is judged as if it were not broken, so a
			// lock still holds. kItemBroken hides the player's kNoEquipKeyword
			// test that comes after it, playerCannotEquip on super mutant
			// armor, so a broken piece with that keyword can come off the
			// player, or go back on, where an unbroken one could not. Only the
			// console or another mod can put the player in one.
			const bool on = stack->IsEquipped();
			const bool back = t_puttingBack == a_handleID;
			auto answer = result;
			if (!on && !back) {
				answer = Result::kItemBroken;
			} else if (result == Result::kItemBroken) {
				answer = Result::kSuccess;
			}

			// CanEquip checked the object before it answered any of the 3.
			if (answer != result) {
				const auto* why = on ? "but may come off" : (back ? "but goes back on" : "so it stays off");
				Trace::For(a_actor != RE::PlayerCharacter::GetSingleton())
					.Line("equip", "{:s} is broken, {:s}", Trace::Who{ item->object }, why);
			}
			return answer;
		}

		// Marks the item being put back for CanEquipHk while the toggle runs.
		// Marked whether the pair runs or not, and whatever bNecOn says:
		// CanEquipHk reads the mark only while the pair runs, and a pair that
		// waits can run again inside the toggle.
		bool PutBackHk(RE::ActorEquipManager* a_manager, RE::Actor* a_actor, const std::uint32_t& a_handleID, std::uint32_t a_stackID,
			const RE::BGSEquipSlot* a_slot, bool a_allowUnequip, bool a_locked)
		{
			if (!g_putBackLink.Holds()) {
				return g_putBackLink(a_manager, a_actor, a_handleID, a_stackID, a_slot, a_allowUnequip, a_locked);
			}
			const auto outer = std::exchange(t_puttingBack, a_handleID);
			const auto done = g_putBackLink(a_manager, a_actor, a_handleID, a_stackID, a_slot, a_allowUnequip, a_locked);
			t_puttingBack = outer;
			return done;
		}
	}

	void Install()
	{
		// Both or neither: the button without the toggle offers what the
		// toggle refuses.
		const auto& canEquip = RE::ID::ActorEquipManager::CanEquip;
		g_held = hxef::Patch::PatchTogether({ { TOGGLE_SITE, canEquip, reinterpret_cast<std::uintptr_t>(&CanEquipHk<0>), &g_canEquipLinks[0] },
			{ BUTTON_SITE, canEquip, reinterpret_cast<std::uintptr_t>(&CanEquipHk<1>), &g_canEquipLinks[1] } });
		if (!g_held) {
			REX::WARN("A broken item that is on will be stuck on.");
			return;
		}
		REX::INFO("A broken item comes off when asked and stays off until it is repaired.");

		// The put back hook only marks what CanEquipHk reads, so it goes in
		// after it or not at all.
		const auto& toggle = RE::ID::ActorEquipManager::ToggleEquipInventoryItem;
		if (!hxef::Patch::PatchCall(PUT_BACK_SITE, toggle, reinterpret_cast<std::uintptr_t>(&PutBackHk), g_putBackLink)) {
			REX::WARN("A broken piece taken off for the barber chair or the surgeon stays off.");
		}
	}

	bool Works()
	{
		return g_held.Intact();
	}
}
