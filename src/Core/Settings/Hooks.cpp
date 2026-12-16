#include "Core/Settings/Settings.h"

#include <span>

// NEC's answers to the hooks of Hxef Core's settings: its lists in NEC.ini's
// order, see Line.cpp, the switch that turns every hook off and the switch
// of the Lock settings button on the main page. Hxef Core
// writes the Settings line from EverySetting, and its Numbers and EverySwitch
// are the numbers and switches of it. The presets are Hxef Core's, see
// hxef/Presets.h. Each answers through the NEC function NEC's own code calls,
// since a NEC file that called a hook another file defines would link the
// library's empty answer beside it.
std::span<const Settings::Gate> hxef::Settings::Gates()
{
	return ::Settings::Gates();
}

std::span<const hxef::Settings::Setting> hxef::Settings::EverySetting()
{
	return ::Settings::EverySetting();
}

Settings::Live<bool>* hxef::Settings::MasterSwitch()
{
	return &::Settings::bNecOn;
}

Settings::Live<bool>* hxef::Settings::LockSwitch()
{
	return &::Settings::bLockSettings;
}
