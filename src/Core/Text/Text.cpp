#include "Core/Text/Text.h"

#include "Core/ListFolders.h"
#include "Core/Reshaped.h"
#include "Core/Text/Lines.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

// The sentences shown outside a repair: the perk page, the corner of the
// screen, and the section titles of the MCM page. Text.h says where the other
// functions are.
namespace Text
{
	namespace
	{
		// The section titles by their id on the page. NEC.ini's sections stay
		// Features, Balance, HUD and Log, the ids of the settings. The Log
		// title is Hxef Core's.
		struct Section
		{
			std::string_view id;
			Key              title;
		};

		constexpr Section SECTIONS[]{
			{ "Wear", WEAR_TITLE },
			{ "Penalties", PENALTIES_TITLE },
			{ "Jams", JAMS_TITLE },
			// The Loot page's price block takes its part's name as its title.
			{ "Prices", PART_PRICES },
			{ "BenchRepairs", BENCH_REPAIRS_TITLE },
			{ "Maintenance", MAINTENANCE_TITLE },
			{ "SpareRepairs", SPARE_REPAIRS_TITLE },
			{ "VendorRepairs", VENDOR_REPAIRS_TITLE },
			{ "HudBar", HUD_BAR_TITLE },
			{ "PowerArmorBar", POWER_ARMOR_BAR_TITLE },
			{ "PickupBar", PICKUP_BAR_TITLE },
			{ "Extras", EXTRAS_TITLE },
			{ "Food", FOOD_TITLE },
			{ "FoodUi", FOOD_UI_TITLE },
			{ "Menus", MENUS_TITLE },
			{ "PenaltyMark", PENALTY_MARK_TITLE },
		};

		// The same titles as lines with no setting behind them, for Hxef Core.
		constexpr auto TITLES = Reshaped<hxef::Text::PageLine>(SECTIONS, [](const Section& a_section) {
			return hxef::Text::PageLine{ a_section.id, a_section.title };
		});

		// The titles, then the main page's line that counts the files of the
		// 5 list folders together, and the line in its place while lines of
		// them were left out. Its hide shows it only while there is a line
		// to count, see lists:Any in UI/Mcm/Hides.h.
		constexpr auto PAGE_LINES = [] {
			std::array<hxef::Text::PageLine, std::size(SECTIONS) + 1> lines{};
			std::ranges::copy(TITLES, lines.begin());
			lines.back() = { "lists.line", LISTS_LINE, ListFolders::ALL, LISTS_SKIPPED_LINE, true };
			return lines;
		}();

		// A crafting perk rank's discount sentence for 1 subject, alone and
		// joined to the repair lock's line, see PerkRepairs.
		struct DiscountKeys
		{
			Key alone;
			Key from;
			Key any;
		};

		constexpr DiscountKeys DISCOUNT_WEAPONS{ PERK_DISCOUNT_WEAPONS, PERK_DISCOUNT_WEAPONS_LOCK_FROM, PERK_DISCOUNT_WEAPONS_LOCK_ANY };
		constexpr DiscountKeys DISCOUNT_ARMOR{ PERK_DISCOUNT_ARMOR, PERK_DISCOUNT_ARMOR_LOCK_FROM, PERK_DISCOUNT_ARMOR_LOCK_ANY };
		constexpr DiscountKeys DISCOUNT_BOTH{ PERK_DISCOUNT_BOTH, PERK_DISCOUNT_BOTH_LOCK_FROM, PERK_DISCOUNT_BOTH_LOCK_ANY };
	}

	std::string PerkRepairs(std::uint32_t a_off, bool a_weapons, bool a_armor, const std::optional<std::string>& a_from)
	{
		if (a_off == 0) {
			return !a_from ? std::string{} : !a_from->empty() ? Say(PERK_PAGE_LOCK_FROM, *a_from) : std::string{ Pick(PERK_PAGE_LOCK_ANY) };
		}
		// A perk pricing neither never gets a line, so the weapons wording it
		// falls back to is never seen.
		const auto& keys = a_weapons && a_armor ? DISCOUNT_BOTH : a_armor ? DISCOUNT_ARMOR : DISCOUNT_WEAPONS;
		return !a_from ? Say(keys.alone, a_off) : !a_from->empty() ? Say(keys.from, a_off, *a_from) : Say(keys.any, a_off);
	}

	std::string PerkScrapper(ScrapperLine a_line)
	{
		switch (a_line) {
		case ScrapperLine::kUncommon:
			return Pick(PERK_SCRAPPER_UNCOMMON);
		case ScrapperLine::kRare:
			return Pick(PERK_SCRAPPER_RARE);
		case ScrapperLine::kUncommonMore:
			return Pick(PERK_SCRAPPER_UNCOMMON_MORE);
		default:
			return Pick(PERK_SCRAPPER_MORE);
		}
	}

	std::string ArmorWornOut(std::string_view a_name)
	{
		return Say(ARMOR_WORN_OUT, a_name);
	}

	std::string SpoiledFood()
	{
		return Pick(SPOILED_FOOD);
	}
}

std::span<const hxef::Text::EnglishLine> hxef::Text::PluginEnglish()
{
	return ::Text::ENGLISH;
}

// The 5 tables of the page's options joined, in the order MenuLine looks a
// key up in.
std::span<const hxef::Text::MenuRow> hxef::Text::MenuRows()
{
	static const auto rows = [] {
		std::vector<MenuRow> joined;
		for (const auto table : { ::Text::MenuSwitches(), ::Text::MenuWear(), ::Text::MenuNumbers(), ::Text::MenuHudLog(), ::Text::MenuButtons() }) {
			for (const auto& row : table) {
				joined.push_back(row);
			}
		}
		return joined;
	}();
	return rows;
}

std::span<const hxef::Text::PageLine> hxef::Text::PageLines()
{
	return ::Text::PAGE_LINES;
}

// Worn item prices off changes what a trader's repair is priced from, which
// Trader repairs and Trader repair price say in a sentence of their own.
std::span<const hxef::Text::SideLine> hxef::Text::SideLines()
{
	static constexpr SideLine LINES[]{ { Piece::kPrices, ::Text::TRADER_OWN_PRICE } };
	return LINES;
}
