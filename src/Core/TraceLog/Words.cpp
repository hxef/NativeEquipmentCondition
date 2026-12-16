#include "Core/TraceLog/Words.h"

#include "hxef/Forms.h"

namespace Trace
{
	namespace detail
	{
		// Hxef Core's words: the name an actor shows, "? [ID]" with no name,
		// "nobody" for none.
		std::string Name(const RE::TESForm* a_form)
		{
			return hxef::Forms::Named(a_form);
		}

		// The empty name kept as it is, " [ID]".
		std::string Name(const Form& a_form)
		{
			return hxef::Forms::Named(a_form.form, hxef::Forms::Nameless::kEmpty, a_form.ref);
		}
	}

	std::string_view TypeName(const RE::BGSDamageType& a_type)
	{
		const char* own = a_type.GetFormEditorID();
		if (own && *own) {
			return own;
		}
		const char* resistance = a_type.data.resistance ? a_type.data.resistance->GetFormEditorIDString().c_str() : nullptr;
		return resistance && *resistance ? resistance : "a damage type";
	}
}
