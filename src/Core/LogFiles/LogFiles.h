#pragma once

#include "hxef/Log.h"
#include "hxef/Plugin.h"

#include <cstddef>

// NEC.log, NEC.papyrus.log and the 5 bug report logs, opened and kept by Hxef
// Core, see hxef/Log.h. NEC gives their sizes, see OPTIONS in main.cpp.
namespace Log
{
	using hxef::Log::MainFile;
	using hxef::Log::MB;
	using hxef::Log::OpenFile;
	using hxef::Log::Shown;

	// A log this big moves along within 1 game start, a guard against a
	// runaway log. Measured over a 32 minute start with the bug report logs
	// on: NEC.log 28 KB, NEC.trace.log 167 KB and NEC.ui.trace.log 304 KB.
	// NEC.npc.trace.log takes about 0.8 KB for each NPC shot or blow that
	// wears, so a big fight writes a few MB. A move runs while the line is
	// written, sometimes inside an NPC's inventory write, so it should be rare.
	inline constexpr std::size_t MAIN_SIZE = 2 * MB;
	inline constexpr std::size_t NPC_TRACE_SIZE = 10 * MB;
	inline constexpr std::size_t GAME_TRACE_SIZE = 10 * MB;
	inline constexpr std::size_t UI_TRACE_SIZE = 10 * MB;
	inline constexpr std::size_t FOOD_TRACE_SIZE = 10 * MB;
	inline constexpr std::size_t PAPYRUS_TRACE_SIZE = 10 * MB;
	inline constexpr std::size_t PAPYRUS_LOG_SIZE = 1 * MB;
}
