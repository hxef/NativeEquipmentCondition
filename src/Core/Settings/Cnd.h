#pragma once

// How a place shows an item's condition, the CND stepper of each place, and
// the Gate a row of Features.cpp turns on with. Included by Settings.h only,
// after Live. Private to this folder.
namespace Settings
{
	// How a place shows an item's condition, the value of its CND stepper on
	// the MCM page: 0 nothing, 1 a bar, 2 a percent.
	enum class Cnd
	{
		kOff,
		kBar,
		kPercent,
	};

	// The CND stepper of 1 place, such as iWeaponCnd. Any number but 0, 1 or
	// 2 reads as the form the place ships with, never as Off.
	class CndStep : public Live<std::int32_t>
	{
	public:
		CndStep(std::string_view a_section, std::string_view a_key, Cnd a_shipped) :
			Live<std::int32_t>(a_section, a_key, static_cast<std::int32_t>(a_shipped)), shipped(a_shipped)
		{}

		[[nodiscard]] Cnd Form() const
		{
			const auto value = GetValue();
			return value >= 0 && value <= static_cast<std::int32_t>(Cnd::kPercent) ? static_cast<Cnd>(value) : shipped;
		}

	private:
		Cnd shipped;
	};

	// The setting a row of Features.cpp turns on with: a switch, or a CND
	// stepper, on at any form but Off, see hxef/Settings.h.
	using hxef::Settings::Gate;
}
