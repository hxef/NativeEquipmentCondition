#pragma once

#include "hxef/Plugin.h"
#include "hxef/Settings.h"

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <variant>

// The plugin's settings, read from NEC.ini in Data\F4SE\Plugins\NEC\Config.
// NEC_custom.ini in the same folder holds the player's changes, so an update
// writes over nothing of theirs. A key in neither file keeps the default
// written here. A key not written here is never read, so a key an older NEC
// had, left in either file, does nothing and NEC.log says nothing of it.
//
// CommonLibF4's setting store reads both files once, as the game starts, and
// nothing reads them again while the game runs. Read a setting where it is
// used, never copy it out. Every bool, float and whole number is a Live one,
// so the MCM page can change it while game threads read it. The page also keeps
// the change in NEC_custom.ini, or in the picked preset's file for a gameplay
// setting, see hxef/Mcm.h and hxef/Presets.h.
//
// A setting added here, in Features.h, Tuning.h or Hud.h is added
// to publish/NEC.ini too, with a line saying what it does, and to
// EVERY_SETTING in Line.cpp in NEC.ini's order. A setting left out of it is
// missing from the Settings line, and neither the MCM page nor a script can
// read or change it. A switch or CND stepper on a row of Features.cpp goes in
// GATES too.
namespace Settings
{
	// Where a setting sits in NEC.ini, which is also its id on the MCM page,
	// and a setting the MCM page can change while game threads read it, see
	// hxef/Settings.h.
	using hxef::Settings::Named;
	using hxef::Settings::Live;
}

// Cnd, Step, CndStep and Gate. Features.h and Hud.h make the steppers.
#include "Core/Settings/Cnd.h"

namespace Settings
{
	// Reading both files as the game starts, the Settings line, a change's
	// line, the log level, keeping a change in NEC_custom.ini or a preset's
	// file, and a switch or number found by its id: Hxef Core's, see
	// hxef/Settings.h. Load reads the picked preset after both files, and
	// Report says what it found, through NEC's answers in Hooks.cpp.
	using hxef::Settings::BaseFile;
	using hxef::Settings::Drop;
	using hxef::Settings::DropAll;
	using hxef::Settings::IsIdOf;
	using hxef::Settings::IsLogLevel;
	using hxef::Settings::Keep;
	using hxef::Settings::Load;
	using hxef::Settings::LogChange;
	using hxef::Settings::LogLevel;
	using hxef::Settings::LogLevelDefaultWord;
	using hxef::Settings::LogLevelIndex;
	using hxef::Settings::LogLevelNow;
	using hxef::Settings::LogLevelWord;
	using hxef::Settings::NumberById;
	using hxef::Settings::ReadKept;
	using hxef::Settings::Report;
	using hxef::Settings::ReportLine;
	using hxef::Settings::SetLogLevel;
	using hxef::Settings::SettingByKey;
	using hxef::Settings::SwitchById;
	using hxef::Settings::UserFile;
}

// [Features]. Each setting joins the setting store as it is made, so they are
// included here, before [Loot], in NEC.ini's order.
#include "Core/Settings/Features.h"

namespace Settings
{
	// Loot. Tunes Worn loot and is read at each roll.

	// How far every ordinary loot roll moves toward worn, below 0, or toward
	// new, above 0, as a share of the way from -100 to 100, see
	// SpawnCondition/Band.cpp. 0 is the plain roll.
	inline Live<std::int32_t> iLootShift{ "Loot", "iLootShift", 0, { .low = -100, .high = 100 } };

	// 1 item in this many ignores its band and rolls across the whole scale, a
	// trader's stock too, see SpawnCondition/Band.h. Counts as 0 to 1000, and
	// 0 means no item does.
	inline Live<std::int32_t> iLootSurpriseOdds{ "Loot", "iLootSurpriseOdds", 100, { .low = 0, .high = 1000 } };

	// How far an area's value moves the roll of loot outside containers, as a
	// multiplier of the built rule, see Provenance/Area.h. Counts as 0 to 5,
	// NaN as 0, and under 0.05, which the slider shows as 0, walks no cell
	// and builds no ladder, see AreaEffect in Provenance.cpp.
	inline Live<float> fLootAreaEffect{ "Loot", "fLootAreaEffect", 1.0F, { .low = 0.0F, .high = 5.0F, .nan = 0.0F } };
}

// [Balance] and [HUD]. Each setting joins the setting store as it is made, so
// they are included here, between [Loot] and [Log], in NEC.ini's order.
#include "Core/Settings/Tuning.h"
#include "Core/Settings/Hud.h"

namespace Settings
{
	// Menu. Locks every setting on NEC's MCM pages: once true, Hxef Core
	// refuses every change and button from them but those of Log detail, Bug
	// report logs and Log files kept, see hxef/Mcm.h. The Lock settings button
	// writes it into NEC_custom.ini, and only an edit of a file and a game
	// restart unlock. It is no row of a page, no preset holds it, and
	// EverySetting leaves it out, see LockSwitch in Hooks.cpp.
	inline Live<bool> bLockSettings{ "Menu", "bLockSettings", false };

	// Log. Read once, as the log is opened. The MCM page sets the level and
	// switches the trace logs on the spot, see SetLogLevel and
	// Trace::Switch.

	// What NEC.log writes, whether the 5 trace logs are written, see
	// TraceLog.h, and how many files each log keeps, see LogFiles.h. The
	// library makes these 3, so each key has 1 object, the one the MCM page
	// changes and NEC reads.
	using hxef::Settings::sLogLevel;
	using hxef::Settings::bTraceLogs;
	using hxef::Settings::iLogFiles;

	// Presets. The preset NEC's main MCM page picked, by its file name
	// without .ini, such as NEC_New_Vegas, and empty for Default, see
	// hxef/Presets.h. The library makes the key too, so it has 1 object, the
	// one NEC reads and keeps.
	using hxef::Settings::PRESET_KEY;
	using hxef::Settings::sPreset;

	// The 7 switches and 2 CND steppers a row of Features.cpp turns on with,
	// and every switch and number in NEC.ini's order, the 37 switches and the
	// 74 numbers, the 6 CND steppers among them. Hxef Core's hooks of the same
	// names answer with these lists, see Hooks.cpp, and its Numbers and
	// EverySwitch are their numbers and switches, in that order.
	[[nodiscard]] std::span<const Gate>                    Gates();
	[[nodiscard]] std::span<const hxef::Settings::Setting> EverySetting();
}
