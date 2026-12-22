#pragma once

#include "Core/Parts.h"
#include "Core/Pieces.h"
#include "Core/Text/Repair.h"

#include "hxef/Patch/Patch.h"
#include "hxef/Plugin.h"
#include "hxef/Text.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The sentences the plugin puts on the screen itself. Most of what it draws is
// a $KEY the game translates. The rest has no key, so NEC brings its own: 1
// file per language in F4SE/Plugins/NEC/Translations, picked by sLanguage in
// the player's Fallout4.ini, with the English compiled in for any line a file
// lacks. Hxef Core reads the file, see hxef/Text.h, and its own lines ship in
// the same file.
//
// A new sentence is 1 line in each of the 12 files of publish/Translations,
// with its note in en.ini, and 1 function in Repair.cpp, for the repair
// question and the bench, declared in Repair.h, or in Trader.cpp, for what a
// trader says, in Tips.cpp, for the loading screen, or in Text.cpp, for the
// rest, declared here. A sentence that names the kind of item takes a bool, or
// a Trade where a trader tells clothing from armor, since Core cannot ask
// Condition which kind it is.
// An option of the MCM page is a row in MenuSwitches.cpp, MenuWear.cpp,
// MenuNumbers.cpp, MenuHudLog.cpp or MenuButtons.cpp, which MenuLine finds,
// with no function of its own. A part's name, a piece's and its phrase are
// rows in Names/Names.h. A grey line of the MCM page is Hxef Core's.
namespace Text
{
	// Reading the language files, once game data is ready, Hxef Core's.
	using hxef::Text::Load;

	// What a trader deals in, named in what a trader says. A trader repairs
	// each kind as far as their stock of it allows, see VendorRepair/Stock.h.
	enum class Trade
	{
		kWeapons,
		kArmor,
		kClothing,
	};

	// Takes the barter screen's word for caps as the screen opens, a_word as
	// the movie translated "$CAPS". When a mod renamed the currency, the 3
	// lines below that name caps use that word until the screen closes: "240
	// tickets".
	void SetCurrency(std::string_view a_word);

	// Back to the language file's word for caps, as the barter screen closes.
	void ForgetCurrency();

	// "240 caps", or "1 cap", the column after the level in a row of the
	// question a trader asks, see VendorRepair.h.
	[[nodiscard]] std::string RepairCaps(std::uint32_t a_caps);

	// "Repaired to 100% for 240 caps.", said once the caps have changed hands.
	[[nodiscard]] std::string RepairPaid(std::uint32_t a_level, std::uint32_t a_caps);

	// "This trader can repair clothing up to 40% condition.", said over the
	// question a trader asks. At 100 it says "This trader can restore clothing
	// to full condition." instead, since "up to 100%" reads as a limit.
	[[nodiscard]] std::string RepairUpTo(std::uint32_t a_ceiling, Trade a_trade);

	// "This trader can repair clothing only up to 40%.", said when REPAIR is
	// pressed on an item the trader can bring no further for its kind.
	[[nodiscard]] std::string RepairCeiling(std::uint32_t a_ceiling, Trade a_trade);

	// "Not enough caps to repair.", said when REPAIR is pressed and the player
	// cannot pay for even the smallest step.
	[[nodiscard]] std::string RepairUnaffordable();

	// "Accept or reset the trade before repairing.", said when REPAIR is
	// pressed while a trade is pending, see VendorRepair/Button.h.
	[[nodiscard]] std::string RepairTradePending();

	// "Repairs up to", the title of the trader's repair sign on the barter
	// screen, see VendorRepair/Sign.h.
	[[nodiscard]] std::string SignTitle();

	// "No repairs", the sign of a trader who repairs no kind.
	[[nodiscard]] std::string SignNone();

	// "Weapons", a kind's name on the sign, which prints the level beside it.
	[[nodiscard]] std::string SignKind(Trade a_trade);

	// "Wpn", a kind's short name, for the sign as 1 line where the names
	// leave it too wide.
	[[nodiscard]] std::string SignKindShort(Trade a_trade);

	// A crafting perk rank's sentence, see CraftingPerks.h and en.ini: the
	// discount a_off on weapons, armor or both by a_weapons and a_armor, joined
	// to the repair lock's start a_from, written as 70.5 or 50 (empty is any
	// condition), else either one alone, else nothing. Each form is a key of
	// its own, so every language joins the 2 its own way.
	[[nodiscard]] std::string PerkRepairs(std::uint32_t a_off, bool a_weapons, bool a_armor, const std::optional<std::string>& a_from);

	// What a rank of Scrapper adds to a spare repair, told by the quest stage
	// the rank runs, see TellScrapper in CraftingPerks/Perks.cpp. The ranks
	// named here are the ones that run each stage in vanilla.
	enum class ScrapperLine : std::uint8_t
	{
		kUncommon,      // PerksQuest's stage 1610, rank 1: the uncommon components
		kRare,          // PerksQuest's stage 1620, rank 2: the rare components
		kUncommonMore,  // DLC03MQ00's stage 200, Far Harbor's rank 3: more for the uncommon ones
		kMore,          // none of them or more than 1: "restore even more condition"
	};

	// "Spares used to repair weapons and armor at the workbench also restore
	// condition for their uncommon components.", a_line's sentence, added to
	// a rank of Scrapper while spare repair is on.
	[[nodiscard]] std::string PerkScrapper(ScrapperLine a_line);

	// "Combat Armor Chest Piece is worn out.", said in the corner when a piece
	// the player wears reaches 0.
	[[nodiscard]] std::string ArmorWornOut(std::string_view a_name);

	// "Spoiled food", what a chemistry station's Fertilizer row needs, shown
	// with its count as the station shows a component. See
	// FoodSpoil/Fertilizer.cpp.
	[[nodiscard]] std::string SpoiledFood();

	// The tips the loading screen shows now and then, on wear, the bench, a
	// trader's repairs, broken gear, jams, loot and food. See LoadingTips.h.
	// BenchTip tells of supplies while a_supplies, and of the mod lock at full.
	[[nodiscard]] std::string WearTip();
	[[nodiscard]] std::string BenchTip(std::uint32_t a_modifyFloor, bool a_supplies);
	[[nodiscard]] std::string TraderTip();
	[[nodiscard]] std::string BrokenTip();
	[[nodiscard]] std::string JamTip();
	[[nodiscard]] std::string LootTip();
	[[nodiscard]] std::string FoodTip();

	// A line of the MCM page by its id, and what a help line's id adds to its
	// setting's key, Hxef Core's. NEC's rows come from the tables MenuRows
	// joins and its section titles from PageLines, see Text.cpp.
	using hxef::Text::MENU_HELP;
	using hxef::Text::MenuLine;

	// a_help, a HUD bar slider's help, then "Default: 1170." with the bar's
	// default place on the page.
	[[nodiscard]] std::string MenuHudBarDefault(std::string_view a_help, std::int32_t a_number);

	// A part's name in the player's language and in English, who reads a
	// line, the grey lines of the MCM page about parts left to other mods, a
	// setting's English name, "A, B and C", and the player's language and its
	// layout: Hxef Core's, see hxef/Text.h.
	using hxef::Text::Layout;
	using hxef::Text::LayoutNow;
	using hxef::Text::List;
	using hxef::Text::MenuNoEffect;
	using hxef::Text::MenuNoteHelp;
	using hxef::Text::MenuNoteRest;
	using hxef::Text::MenuTopIntro;
	using hxef::Text::MenuTopMore;
	using hxef::Text::MenuTopOwner;
	using hxef::Text::MenuVersionHelp;
	using hxef::Text::Out;
	using hxef::Text::PartLines;
	using hxef::Text::PartLogName;
	using hxef::Text::PartName;
	using hxef::Text::PartPieces;
	using hxef::Text::PieceNames;
	using hxef::Text::SettingLines;
	using hxef::Text::SettingLogName;
}
