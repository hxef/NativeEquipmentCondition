#include "Core/OtherSide.h"

namespace OtherSide
{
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

	RE::NiPointer<RE::TESObjectREFR> TraderChest()
	{
		const auto menu = Barter();
		return menu ? menu->vendorChestRef.get() : RE::NiPointer<RE::TESObjectREFR>{};
	}
}
