#pragma once

#include "Core/Parts.h"
#include "Core/Pieces.h"
#include "Core/Settings/Settings.h"
#include "Core/Text/Text.h"

#include "hxef/Plugin.h"
#include "hxef/Text.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <string>
#include <string_view>

// 1 sentence by its key, and picking the player's language. Private to this
// folder and its Menu and Names folders.
namespace Text
{
	// 1 line of the language files, by its place in en.ini, NEC's own lines
	// in the plugin's table, see hxef/Text.h.
	using hxef::Text::Key;

	// A line's key as en.ini names it, and its English, as Hxef Core reads
	// them, see hxef::Text::PluginEnglish.
	using hxef::Text::EnglishLine;
}

// 1 Key per line of publish/Translations/en.ini, named as there, and ENGLISH,
// every line's English in en.ini's order. The build writes it into the build
// folder from en.ini, see lib/hxefcore/xmake/texts.lua.
#include "Core/Text/Keys.h"

namespace Text
{
	// Full condition, as a whole percent.
	inline constexpr std::uint32_t FULL = 100;

	// The line in the player's language or in English, whether a language
	// file has it, the English for NEC.log, and the line with its {0} {1}
	// slots filled, each Hxef Core's, see hxef/Text.h.
	using hxef::Text::InEnglish;
	using hxef::Text::Pick;
	using hxef::Text::PickFor;
	using hxef::Text::Say;
	using hxef::Text::SayFor;
	using hxef::Text::Translated;

	// The key en.ini names a_name, in any case, or none.
	[[nodiscard]] inline std::optional<Key> KeyOf(std::string_view a_name)
	{
		return hxef::Text::KeyOf(a_name, hxef::Text::Table::kPlugin);
	}

	// One option of the MCM page: the setting it changes, its name and the
	// help line under it, see hxef/Text.h. A feature switch with no name of
	// its own takes the name of the part it stands for, see hxef::PartOf in
	// hxef/Feature.h. A name has no comma, since the grey lines list names.
	using hxef::Text::MenuRow;

	// The 24 switches and steppers with a name of their own, bNecOn,
	// bPlainApparelNeverWears, bWorkbenchRepair, bTraderSign, bSpareRepair,
	// iPipboyRepair, iUnscrappableSpares, iKeepSpareMods, iSpareModRows,
	// iRepairBoxRow, iRepairLock, bLockSpares, bRepairBoxColumns,
	// bRepairBoxGains, iWeaponCnd, iPowerArmorCnd, iQuickContainerCnd,
	// iItemCardCnd, bCardWearRate, bPowerArmorCardCnd, iCndDecimals,
	// bCndColumn, bFridgeIcon and bTraceLogs, in MenuSwitches.cpp,
	// the 10 wear speeds, in MenuWear.cpp, the 3 Loot numbers, the 31
	// Balance numbers and the 3 Balance switches
	// bFusionCorePricesFollowCharge, bPowerArmorPricesFollowCondition and
	// bSuppliesCountAsComponents, in MenuNumbers.cpp, and the 17 HUD
	// sliders, the 3 HUD steppers and the 19 HUD switches, in
	// MenuHudLog.cpp, each in NEC.ini's order, and the UI page's Reset UI
	// settings, in MenuButtons.cpp. The Preset rows of the main page are
	// Hxef Core's.
	[[nodiscard]] std::span<const MenuRow> MenuSwitches();
	[[nodiscard]] std::span<const MenuRow> MenuWear();
	[[nodiscard]] std::span<const MenuRow> MenuNumbers();
	[[nodiscard]] std::span<const MenuRow> MenuHudLog();
	[[nodiscard]] std::span<const MenuRow> MenuButtons();

	// One part's name, see Core/Parts.h. Each table keeps the enum's order. A
	// name has no comma, since it goes into lists.
	struct PartRow
	{
		Part part;
		Key  name;
	};

	// Whether a_rows hold 1 row a part, from a_first to a_last in the enum's
	// order, so a part's name is found by its place.
	consteval bool PartsInOrder(std::span<const PartRow> a_rows, Part a_first, Part a_last)
	{
		const auto first = static_cast<std::size_t>(a_first);
		for (std::size_t i = 0; i < a_rows.size(); i++) {
			if (static_cast<std::size_t>(a_rows[i].part) != first + i) {
				return false;
			}
		}
		return a_rows.size() == static_cast<std::size_t>(a_last) - first + 1;
	}

	// One piece's name, or the phrase a setting's sentence uses for it, see
	// Core/Pieces.h. The tables are in Names/Names.h. Pieces that share a name
	// share its key. A name stands alone in brackets after its part's name,
	// "Worn weapon damage (energy gun damage)", and in a list after
	// "Still works:", so it has no comma and needs no capital.
	using hxef::Text::PieceWords;

	// "A, B, C", "Still works: A.", or on the page "The rest still works."
	// past 3 pieces, and 2 sentences on 1 line, each Hxef Core's.
	using hxef::Text::Commas;
	using hxef::Text::Sentences;
	using hxef::Text::StillWorks;
}
