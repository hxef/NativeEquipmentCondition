#include "UI/Mcm/Bridge.h"

#include "Core/Settings/Settings.h"
#include "Core/Text/Text.h"
#include "UI/Mcm/Hides.h"

#include "hxef/Flash.h"
#include "hxef/Mcm.h"

#include <optional>
#include <span>
#include <string>
#include <string_view>

// NEC's answers to Hxef Core's questions about NEC's own rows of the MCM
// page: its hides, the HUD bar sliders shown from the bar's own place, and
// what a change sets going, through HudBar.cpp and FollowUps.cpp. The page
// itself is Hxef Core's, the Preset rows with it.
std::span<const hxef::Mcm::Hide> hxef::Mcm::Hides()
{
	return ::Mcm::HIDES;
}

// A HUD bar slider's name with the bar's own place in it.
std::optional<std::string> hxef::Mcm::PluginText(std::string_view a_id)
{
	const auto number = ::Mcm::HudBarDefault(a_id);
	if (!number) {
		return std::nullopt;
	}
	const auto line = ::Text::MenuLine(a_id);
	if (line.empty()) {
		return std::nullopt;
	}
	return hxef::Flash::HtmlEscaped(::Text::MenuHudBarDefault(line, *number));
}

void hxef::Mcm::Followed(const Settings::Named& a_setting)
{
	::Mcm::Followed(a_setting);
}

// A HUD bar slider shown from the bar's own place.
std::optional<double> hxef::Mcm::PluginValue(std::string_view a_id)
{
	return ::Mcm::HudBarValue(a_id);
}

std::optional<bool> hxef::Mcm::PluginSet(std::string_view a_id, double& a_value)
{
	if (!::Mcm::IsHudBar(a_id)) {
		return std::nullopt;
	}
	const auto shift = ::Mcm::HudBarShift(a_id, static_cast<float>(a_value));
	if (!shift) {
		return false;
	}
	a_value = *shift;
	return std::nullopt;
}

// The HUD bar sliders' ends.
bool hxef::Mcm::PluginPageWork(Scaleform::GFx::Value& a_entries)
{
	return ::Mcm::HudBarRanges(a_entries);
}
