#pragma once

#include "hxef/Plugin.h"

#include <format>
#include <string>
#include <string_view>

// How a line names an actor, a form and a damage type. TraceLog.h includes
// it, and every other file includes TraceLog.h for it.
namespace Trace
{
	// An actor in a line: the name the player sees and the form ID in brackets,
	// since a fight is often several actors with 1 name. The name is looked up
	// as the line is written, so a switched off line never calls into the
	// engine for it.
	struct Who
	{
		const RE::TESForm* form{ nullptr };
	};

	// A form in a line by its own name and its form ID, "Combat Rifle
	// [000DF42E]", and " [000DF42E]" for a form with no name, see
	// hxef::Forms::Named. With hxef::Forms::RefName::kBase a reference goes by
	// its base's name. Looked up as the line is written, as Who is.
	struct Form
	{
		const RE::TESForm*   form{ nullptr };
		hxef::Forms::RefName ref{ hxef::Forms::RefName::kOwn };
	};

	namespace detail
	{
		[[nodiscard]] std::string Name(const RE::TESForm* a_form);
		[[nodiscard]] std::string Name(const Form& a_form);
	}

	// A damage type in a line. It has no name, and the game keeps no editor
	// ID for most forms unless another DLL mod keeps them. The resistance it
	// is checked against keeps its own, such as EnergyResist.
	[[nodiscard]] std::string_view TypeName(const RE::BGSDamageType& a_type);
}

// Lets a Trace::Who stand in a format string wherever a name would.
template <>
struct std::formatter<Trace::Who> : std::formatter<std::string_view>
{
	auto format(const Trace::Who& a_who, std::format_context& a_context) const
	{
		return std::formatter<std::string_view>::format(Trace::detail::Name(a_who.form), a_context);
	}
};

// Lets a Trace::Form stand in a format string wherever a name would.
template <>
struct std::formatter<Trace::Form> : std::formatter<std::string_view>
{
	auto format(const Trace::Form& a_form, std::format_context& a_context) const
	{
		return std::formatter<std::string_view>::format(Trace::detail::Name(a_form), a_context);
	}
};
