#include "Core/OtherSide.h"

#include "hxef/Flash.h"

#include <algorithm>

namespace OtherSide
{
	namespace
	{
		// Adds a_mine to a_menu's list of what changed on the player's side,
		// each once, and builds the lines of those items again. That changes
		// the list's data only, see Redraw.
		void RelistMine(RE::ContainerMenuBase& a_menu, std::span<RE::TESBoundObject* const> a_mine)
		{
			if (a_mine.empty()) {
				return;
			}
			auto& changed = a_menu.partialPlayerUpdateList;
			for (const auto* food : a_mine) {
				if (std::ranges::find(changed, food) == changed.end()) {
					changed.push_back(food);
				}
			}
			a_menu.UpdateList(false);
		}

		// Has the movie draw both lists again from their data, as vanilla's
		// sort button does after its UpdateList. Without it 2 lines merged
		// into 1 stay drawn as 2, and a hover draws the new line over the
		// top row. UI replacers keep the name, since the game calls it.
		void Redraw(RE::ContainerMenuBase& a_menu)
		{
			hxef::Flash::Call(a_menu.menuObj, "InvalidateLists");
		}
	}

	Scaleform::Ptr<RE::BarterMenu> Barter()
	{
		const auto* ui = RE::UI::GetSingleton();
		return ui ? ui->GetMenu<RE::BarterMenu>() : nullptr;
	}

	RE::NiPointer<RE::TESObjectREFR> Container()
	{
		const auto* ui = RE::UI::GetSingleton();
		const auto  menu = ui ? ui->GetMenu<RE::ContainerMenu>() : nullptr;
		return menu ? menu->containerRef.get() : RE::NiPointer<RE::TESObjectREFR>{};
	}

	RE::NiPointer<RE::TESObjectREFR> Purse(RE::BarterMenu* a_menu)
	{
		if (!a_menu) {
			return {};
		}
		if (auto chest = a_menu->vendorChestRef.get()) {
			return chest;
		}
		return a_menu->vendorActor.get();
	}

	RE::NiPointer<RE::TESObjectREFR> TraderPurse()
	{
		return Purse(Barter().get());
	}

	void Recopy(RE::BarterMenu& a_menu)
	{
		auto*      data = RE::TESDataHandler::GetSingleton();
		const auto trader = a_menu.vendorActor.get();
		if (!data || !trader) {
			return;
		}
		a_menu.SetContainerRef(data->BuildBarterContainer(trader.get()));
		a_menu.UpdateList(true);
	}

	void Relist(std::span<RE::TESBoundObject* const> a_mine, bool a_theirs)
	{
		const auto* ui = RE::UI::GetSingleton();
		if (!ui) {
			return;
		}
		if (a_mine.empty() && !a_theirs) {
			return;
		}
		if (const auto menu = ui->GetMenu<RE::ContainerMenu>()) {
			RelistMine(*menu, a_mine);
			if (a_theirs) {
				menu->UpdateList(true);
			}
			Redraw(*menu);
			return;
		}
		if (const auto menu = ui->GetMenu<RE::BarterMenu>()) {
			RelistMine(*menu, a_mine);
			if (a_theirs && menu->barteredItems.empty()) {
				Recopy(*menu);
			}
			Redraw(*menu);
		}
	}
}
