#include "UI/Mcm/Bridge.h"

#include "Core/Text/Menu/MenuButtons.h"

#include "hxef/Box.h"
#include "hxef/Mcm.h"

#include <cstdint>
#include <span>
#include <string_view>
#include <utility>
#include <vector>

// The Reset UI settings button on NEC's UI page. Its CallExternalFunction runs
// f4se.plugins["Native Equipment Condition"].ResetUi() in MCM's movie, the
// object F4SE gives NEC as the movie loads, where Hxef Core puts the function
// of each button of Buttons below. Hxef Core's Preset rows add Reset preset
// and Delete preset there beside it. It asks first in NEC's box through
// hxef::Box::Confirm, whose last button is CANCEL, so Tab, Escape and the
// Cancel key cancel too, see hxef::Box::Install. Only the yes button changes
// anything.
namespace Mcm
{
	namespace
	{
		// Which button pressed.
		enum class Button : std::uintptr_t
		{
			kResetUi,
		};

		// The function names config.json's buttons call, and their buttons.
		constexpr std::pair<const char*, Button> FUNCTIONS[]{
			{ "ResetUi", Button::kResetUi },
		};

		// After RESET on the UI page's box, as an F4SE task, so a box it opens
		// queues after this one. Every setting of the page goes back to its
		// default, and the page draws again with them.
		bool ResetUi()
		{
			const auto changed = ResetUiPage();
			REX::INFO("Reset UI settings put {:d} {:s} of the UI page back to the default.", changed, changed == 1 ? "setting" : "settings");
			return true;
		}

		// A press while NEC's box is up or waiting does nothing, so a second
		// press before the box draws opens no second box.
		void Press(Button)
		{
			hxef::Box::Confirm({ .button = "Reset UI settings"sv, .body = Text::MenuUiReset(), .yes = hxef::Box::RESET_WORD, .owed = "UI reset"sv, .when = hxef::Box::Yes::kAsTask },
				ResetUi);
		}

		template <Button B>
		void PressOf()
		{
			Press(B);
		}
	}
}

// NEC's button for Hxef Core, with the name and help of its row in
// MenuButtons.cpp, in FUNCTIONS' order.
std::span<const hxef::Mcm::Button> hxef::Mcm::Buttons()
{
	static const auto buttons = [] {
		constexpr void (*PRESSES[])(){ ::Mcm::PressOf<::Mcm::Button::kResetUi> };
		std::vector<Button> rows;
		for (const auto& [name, button] : ::Mcm::FUNCTIONS) {
			if (const auto lines = ::Text::MenuButton(name)) {
				rows.push_back({ name, lines->name, lines->help, PRESSES[std::to_underlying(button)] });
			}
		}
		return rows;
	}();
	return buttons;
}
