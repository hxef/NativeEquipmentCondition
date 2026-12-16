#include "Core/Text/Names/Names.h"

#include <span>

// The tables of Names.h, for Hxef Core.
std::span<const hxef::PartRow> hxef::Parts()
{
	return ::Text::PART_ROWS;
}

std::span<const hxef::Text::PieceWords> hxef::Text::PieceNameRows()
{
	return ::Text::PIECE_NAMES;
}

std::span<const hxef::Text::PieceWords> hxef::Text::PiecePhrases()
{
	return ::Text::PHRASES;
}
