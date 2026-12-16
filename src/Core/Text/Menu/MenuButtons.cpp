#include "Core/Text/Menu/MenuButtons.h"

#include "Core/Settings/Settings.h"
#include "Core/Text/Lines.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>

// The name and help line of the UI page's reset button, see MenuLine in
// Text.h, and the body of NEC's box after it.
namespace Text
{
	namespace
	{
		// The button is no setting of NEC.ini, so it names its id on the
		// page itself, as config.json gives it.
		constexpr Settings::Named RESET_UI_ROW{ "UI", "ResetUi" };

		constexpr MenuRow ROWS[]{
			{ &RESET_UI_ROW, UI_RESET_NAME, UI_RESET_HELP },
		};
	}

	std::span<const MenuRow> MenuButtons()
	{
		return ROWS;
	}

	std::optional<ButtonLines> MenuButton(std::string_view a_id)
	{
		for (const auto& line : ROWS) {
			if (line.setting->key == a_id && line.name) {
				return ButtonLines{ *line.name, line.help };
			}
		}
		return std::nullopt;
	}

	std::string MenuUiReset()
	{
		return Pick(UI_RESET_BODY);
	}
}
