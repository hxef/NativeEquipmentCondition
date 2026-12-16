#pragma once

#include <array>
#include <cstddef>

// A table of NEC's in the shape Hxef Core reads it, row by row, while
// compiling, so both read 1 table: Reshaped<hxef::PageLine>(SECTIONS,
// [](const Section& a_row) { return hxef::Text::PageLine{ a_row.id, ... }; }).
template <class To, class From, std::size_t N, class Each>
[[nodiscard]] consteval std::array<To, N> Reshaped(const From (&a_rows)[N], Each a_each)
{
	std::array<To, N> rows{};
	for (std::size_t i = 0; i < N; i++) {
		rows[i] = a_each(a_rows[i]);
	}
	return rows;
}
