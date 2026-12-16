#include "Core/Pieces.h"

#include "Core/PieceRows.h"
#include "Core/Text/Names/Names.h"

#include "hxef/Parts.h"

#include <span>

// Hxef Core's checks of NEC's piece rows, see Core/PieceRows.h, while
// compiling.
namespace
{
	// 1 row a piece, in the enum's order.
	static_assert(PIECES.size() == PIECE_COUNT);
	static_assert(hxef::PiecesInOrder(PIECES));

	// A piece needs only pieces above it, so 1 pass from the top settles every
	// piece, and NO_PIECE only fills the end of its list.
	static_assert(hxef::NeedsAbove(PIECES));

	// Every part has 1 piece shown by the part's name, or 2 or more with
	// names of their own. Only NO_PIECE and the wear no mod can take belong
	// to no part.
	static_assert(hxef::PartsShown(PIECES, Part::kTrace));

	// Every piece shown by a name of its own has 1 name in
	// Core/Text/Names/Names.h.
	static_assert(hxef::NamesOnce(PIECES, Text::PIECE_NAMES));
}

std::span<const hxef::PieceRow> hxef::PieceRows()
{
	return PIECES;
}
