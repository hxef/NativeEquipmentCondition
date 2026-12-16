#pragma once

#include <array>
#include <string_view>

// The 5 folders under F4SE/Plugins/NEC whose .ini files NEC reads as lists,
// each as its reader's hxef::ListFiles::List names it, and all 5 for the
// main MCM page's line that counts them together.
namespace ListFolders
{
	inline constexpr std::string_view EXCLUDE = "Exclude";
	inline constexpr std::string_view FOOD = "Food";
	inline constexpr std::string_view FRIDGE = "Fridge";
	inline constexpr std::string_view TRADERS = "Traders";
	inline constexpr std::string_view WEAR = "Wear";

	inline constexpr std::array ALL{ EXCLUDE, FOOD, FRIDGE, TRADERS, WEAR };
}
