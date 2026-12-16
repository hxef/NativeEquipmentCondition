#pragma once

#include "UI/Roles/Roles.h"

#include <optional>
#include <string>
#include <vector>

// The card the level up perk chart shows for the perk under the mouse: its
// name, the rank stars and the description. The chart puts the stars right
// under the description's last line, so the card always makes room for every
// line, while the field itself is 2 lines high. A level up menu that lists
// perks instead prints the card's words from the picked row of its list.
namespace Roles::PerkCard
{
	// The field the card prints the perk's description in, at vanilla's
	// place, when it is a text field. Nothing for a chart replacer that moved
	// or dropped it.
	[[nodiscard]] std::optional<Value> Description(Scaleform::GFx::Movie& a_movie);

	// 1 row of a perk list a menu fills itself: the perk rank it names and
	// the words the menu prints for it, kept in the member key.
	struct ListRow
	{
		Value              row;
		const RE::BGSPerk* rank = nullptr;
		std::string        words;
		const char*        key = nullptr;
	};

	// Adds a_heard on the stage for the event each perk list sends after its
	// pick moved. In the capture phase, so it runs before the menu, which
	// prints the pick as the event bubbles back up to it. False when the
	// stage refuses one.
	bool HearLists(Value& a_stage, const Value& a_heard);

	// Every row of the list that sent a_event that names a perk rank and
	// carries words, not only the picked one. Empty for any other list.
	[[nodiscard]] std::vector<ListRow> ListRows(Scaleform::GFx::Movie& a_movie, const Value& a_event);

	// Writes a row's words. False when the movie refuses.
	bool SetWords(ListRow& a_row, const std::string& a_words);
}
