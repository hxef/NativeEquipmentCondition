#include "UI/InspectPrice.h"

#include "Core/Parts.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"

#include "hxef/Flash.h"
#include "hxef/Patch/Patch.h"

#include <cstdint>

namespace InspectPrice
{
	namespace
	{
		using Params = Scaleform::GFx::FunctionHandler::Params;

		// What the game does before this, and the Link that says whether the
		// place still runs.
		REL::Relocation<void (*)(RE::BarterMenu*, const Params&)> _Call;
		hxef::Patch::LinkBase                                        g_callLink;

		constexpr auto INSPECT_ITEM = static_cast<std::uintptr_t>(RE::ContainerMenuBase::CodeObjectFunction::kInspectItem);

		// Every call from the screen's movie. The inspect button reads the
		// highlight off the menu object, as the vanilla handler does, and
		// GetItemValue sets the direction from whose item the row is before it
		// prices it.
		void CallHk(RE::BarterMenu* a_menu, const Params& a_params)
		{
			if (Settings::bInspectPrice.GetValue() && g_callLink.Live() && a_menu &&
				reinterpret_cast<std::uintptr_t>(a_params.userData) == INSPECT_ITEM) {
				const auto index = hxef::Flash::Number(a_menu->menuObj, "selectedIndex"sv, -1.0);
				const auto inContainer = hxef::Flash::Bool(a_menu->menuObj, "containerIsSelected"sv);
				if (index >= 0.0) {
					const auto row = static_cast<std::uint32_t>(index);
					const auto price = a_menu->GetItemValue(row, inContainer);
					Trace::Line("menu", "Inspect on row {:d} of the {:s} half, priced at {:d} for its owner's side",
						row, inContainer ? "trader's" : "player's", price);
				}
			}
			_Call(a_menu, a_params);
		}
	}

	void Install()
	{
		const auto& menu = RE::BarterMenu::VTABLE[0];
		const auto call = hxef::Patch::PatchSlot(menu, { 0x01, 0x01 }, CallHk, "inspect price", NO_PART, true, &g_callLink);
		if (!call) {
			return;
		}
		_Call = *call;

		REX::INFO("The inspect screen at a trader prices an item for the side it is on, "
				  "what the trader charges for theirs and pays for the player's.");
	}
}
