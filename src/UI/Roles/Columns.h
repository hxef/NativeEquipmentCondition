#pragma once

#include "UI/Roles/Roles.h"

#include <string_view>

// The list columns a menu movie lets mods add: a class of the movie's own,
// named in Conventions.h, whose settings hold a comma list of item card rows
// that each get a column in the movie's item lists. Its lists keep only the
// 3 of those columns most stacks have. Where the movie also holds list
// columns of their own, which skip that pick, the row gets one of those.
// Found by the class and its members, never by a mod's name.
namespace Roles
{
	// Whether a_movie's lists take column keys from its own settings. While
	// a_give, a_row joins those keys once the settings have loaded, so the
	// movie draws that row's column itself, and sorts by it where its lists
	// sort. A row already in the keys is not added again. Where the movie
	// holds own columns, the row's column is one of them from then on, made
	// again when a Pip-Boy page loads anew, so it is no longer 1 of the 3 the
	// lists pick. It prints and sorts the cells the keys make. Where that
	// fails, the keys alone give the column as before. Either way the row
	// gets 1 column. All of it lives in the movie's memory only and goes with it, so nothing
	// is taken back and no file is written. True whenever the keys were
	// found, with a_give off too, so the caller learns the shape either way.
	[[nodiscard]] bool GiveColumn(Scaleform::GFx::Movie& a_movie, std::string_view a_row, bool a_give);
}
