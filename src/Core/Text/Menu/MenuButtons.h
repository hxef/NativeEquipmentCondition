#pragma once

#include "hxef/Text.h"

#include <optional>
#include <string>
#include <string_view>

// The words of the UI page's Reset UI settings button in the player's
// language, kept apart from Text.h, which is at its size limit. Its name and
// help line are MenuLine's, see Text.h. The Preset rows of the main page are
// Hxef Core's, words and boxes with them.
namespace Text
{
	// The body of NEC's box after Reset UI settings.
	[[nodiscard]] std::string MenuUiReset();

	// The name and help line of the button a_id, Reset UI settings, as Hxef
	// Core keys them, or nothing for another id.
	struct ButtonLines
	{
		hxef::Text::Key name;
		hxef::Text::Key help;
	};

	[[nodiscard]] std::optional<ButtonLines> MenuButton(std::string_view a_id);
}
