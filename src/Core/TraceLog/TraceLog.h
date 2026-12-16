#pragma once

#include "Core/TraceLog/Words.h"

#include "hxef/Plugin.h"
#include "hxef/Trace.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <string>
#include <string_view>
#include <utility>

// 5 more log files, for lines that arrive in floods: one per shot, per hit and
// per item spawned, thousands a minute in a fight. NEC.log keeps what was
// patched and what went wrong. The rest goes to:
//
//   NEC.trace.log          the player's game: shots, wear, damage, spawns
//   NEC.ui.trace.log       the menus: what was drawn, where, from what
//   NEC.npc.trace.log      everybody else's fighting
//   NEC.food.trace.log     food spoiling: stacks stamped, spoiled and eaten
//   NEC.papyrus.trace.log  the calls and events of the script NEC
//
// All 6 sit in Documents\My Games\<save folder>\F4SE\NEC, see LogFiles.h.
// Hxef Core writes them, see hxef/Trace.h, from the files NEC lists in
// OPTIONS in main.cpp.
// bTraceLogs switches the 5 on together, see Settings.h. Anything that can
// happen more than once in a session goes here, not in NEC.log. UI_TAGS and
// FOOD_TAG decide between the first 2 files and the food file. The NPC file
// and the Papyrus file are asked for by name through Npc and Papyrus below,
// since a damage line reads the same whoever struck the blow.
//
// A file reads as blocks. A header line with a tag in capitals opens one, SHOT
// or MELEE, with the clock time and the thread. The lines below carry a
// lowercase tag and the milliseconds since the header:
//
//     18:53:01.663  SHOT    Combat Rifle [000DF42E]              thread 2348
//             +0ms  wear    Combat Rifle [000DF42E] 0.914 -> 0.734 (-0.180)
//             +2ms  damage  attack2  health 0.734  90.00 x 0.7477 = 67.29
//           +268ms  hit     Naomi with Combat Rifle [000DF42E]  physical 67.29
//
// A line with no block open becomes a header of its own. A line names its
// thread only when it differs from the header's. Each Mark opens a block in
// all 5 files at once: the plugin starting, the main menu, a save loading
// and loaded, a new game, a full reset and every file loaded.
namespace Trace
{
	using hxef::Trace::Begin;
	using hxef::Trace::Count;
	using hxef::Trace::First;
	using hxef::Trace::Group;
	using hxef::Trace::IsOpen;
	using hxef::Trace::Line;
	using hxef::Trace::Mark;
	using hxef::Trace::Once;
	using hxef::Trace::Open;
	using hxef::Trace::Switch;
	using hxef::Trace::Wanted;

	// Tags switched off. Each floods the log once its code works: 1 equip
	// rebuilds the card and the price of every weapon carried, the combat
	// health line is repeated by the damage line under it, and each stack a
	// cell loading hands its characters and containers is a loot line, which
	// the spawn block counts instead. Take a tag out while working on its
	// code.
	inline constexpr std::string_view QUIET[]{ "card", "price", "health", "loot" };

	// Tags whose lines go to the UI file. Split by tag and not by source file,
	// because what a menu prints is often worked out in gameplay code, such as
	// the item card's damage in HealthDamage/Card.cpp.
	inline constexpr std::string_view UI_TAGS[]{ "menu", "cnd", "card", "price" };

	// The tag whose lines go to the food file.
	inline constexpr std::string_view FOOD_TAG = "food";

	// NEC.npc.trace.log, the 3rd file of OPTIONS. QUIET applies here too.
	using Npc = hxef::Trace::Named<2, true>;

	// NEC.papyrus.trace.log, the 5th file of OPTIONS, 1 block per call of a
	// script. Its Hold and Release keep a thread's lines for the tries of a
	// script's call, see Papyrus/Waiting.h.
	using Papyrus = hxef::Trace::Named<4, false>;

	// The files a line about somebody's item goes to: the NPC file for theirs,
	// the player's files for the player's own. For a reader both share, so it
	// writes each line once: Trace::For(a_theirs).Line("wear", ...).
	struct Files
	{
		bool theirs{ false };

		template <class... T>
		void Begin(std::string_view a_tag, std::format_string<T...> a_fmt, T&&... a_args) const
		{
			if (theirs) {
				Npc::Begin(a_tag, a_fmt, std::forward<T>(a_args)...);
			} else {
				Trace::Begin(a_tag, a_fmt, std::forward<T>(a_args)...);
			}
		}

		template <class... T>
		void Line(std::string_view a_tag, std::format_string<T...> a_fmt, T&&... a_args) const
		{
			if (theirs) {
				Npc::Line(a_tag, a_fmt, std::forward<T>(a_args)...);
			} else {
				Trace::Line(a_tag, a_fmt, std::forward<T>(a_args)...);
			}
		}
	};

	[[nodiscard]] constexpr Files For(bool a_theirs) noexcept
	{
		return Files{ a_theirs };
	}
}
