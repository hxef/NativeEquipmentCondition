#pragma once

// How a place shows an item's condition, the class of every stepper, the CND
// stepper of each place, and the Gate a row of Features.cpp turns on with.
// Included by Settings.h only, after Live. Private to this folder.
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

	// A stepper whose values are the members of Enum from 0 to Last. Any
	// other number reads as the value it ships with, through Live's ends.
	template <class Enum, Enum Last>
	class Step : public Live<std::int32_t>
	{
	public:
		Step(std::string_view a_section, std::string_view a_key, Enum a_shipped) :
			Live<std::int32_t>(a_section, a_key, static_cast<std::int32_t>(a_shipped),
				{ .low = 0, .high = static_cast<std::int32_t>(Last), .outside = static_cast<std::int32_t>(a_shipped) })
		{}

		[[nodiscard]] Enum Form() const { return static_cast<Enum>(Held()); }
	};

	// The CND stepper of 1 place, such as iWeaponCnd. Any number but 0, 1 or
	// 2 reads as the form the place ships with, never as Off.
	using CndStep = Step<Cnd, Cnd::kPercent>;

	// The setting a row of Features.cpp turns on with: a switch, or a CND
	// stepper, on at any form but Off, see hxef/Settings.h.
	using hxef::Settings::Gate;
}
