#include "UI/Repair/Workbench/InspectHint.h"

#include "UI/Repair/RepairHint.h"

#include "hxef/Flash.h"

#include <cstdint>
#include <optional>
#include <span>

namespace Workbench::Inspect
{
	namespace
	{
		// -------------------------------------------------------------------
		// The hint and RENAME
		// -------------------------------------------------------------------

		// The member NEC's hint on this screen carries, see RepairHint.h.
		constexpr std::string_view MARK = "NECInspectRepair"sv;

		// A RENAME hint, which a mod that renames any item can add to the
		// inspect screen, on T as well. While REPAIR shows it is hidden, so T
		// has 1 meaning on screen, and it shows again once REPAIR goes. False
		// leaves RENAME as the movie draws it.
		constexpr bool RENAME_GIVES_WAY = true;

		// Called by 1 bar's list once for each hint, with the hint and its
		// place in the list. Hiding, it hides the first RENAME hint on show
		// and keeps its place. Showing, it shows only the hint at that place,
		// so a RENAME the movie or another mod hid stays hidden.
		class Renamer final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				if (a_params.argCount < 2 || !hxef::Flash::IsAnyNumber(a_params.args[1]) ||
					hxef::Flash::String(a_params.args[0], "ButtonText"sv) != RepairHint::RENAME_WORD ||
					hxef::Flash::Bool(a_params.args[0], "ButtonVisible"sv) == shown) {
					return;
				}
				const auto at = static_cast<std::uint32_t>(hxef::Flash::AsNumber(a_params.args[1]));
				if (hidden ? *hidden != at : shown) {
					return;
				}
				if (hxef::Flash::Set(a_params.args[0], "ButtonVisible"sv, Value(shown))) {
					hidden = shown ? std::nullopt : std::optional{ at };
				}
			}

			bool                         shown = false;
			std::optional<std::uint32_t> hidden;  // the place of the RENAME NEC hid on this screen
		};

		// Lives as long as the plugin, see hxef/Flash.h.
		Renamer g_renamer;

		// Hides a visible RENAME hint of a_bar while REPAIR shows, and shows
		// the one NEC hid once it goes.
		void GiveWay(RE::ExamineMenu& a_menu, Roles::Bars::Hints& a_bar, bool a_repair)
		{
			if (!RENAME_GIVES_WAY || (!a_repair && !g_renamer.hidden)) {
				return;
			}
			g_renamer.shown = !a_repair;
			Value visit;
			a_menu.uiMovie->CreateFunction(&visit, &g_renamer);
			hxef::Flash::Call(a_bar.list, "forEach", std::span{ &visit, 1 });
			if (!a_repair) {
				// Forgotten whether it showed again here or is no longer there.
				g_renamer.hidden.reset();
			}
		}
	}

	// -------------------------------------------------------------------
	// The hint
	// -------------------------------------------------------------------

	Value FindHint(RE::ExamineMenu& a_menu)
	{
		return RepairHint::Find(a_menu, MARK);
	}

	bool Offered(const Value& a_hint)
	{
		return hxef::Flash::Bool(a_hint, "ButtonVisible"sv) && hxef::Flash::Bool(a_hint, "ButtonEnabled"sv);
	}

	std::optional<Roles::Bars::Hints> Placed(RE::ExamineMenu& a_menu, Value& a_hint, Scaleform::GFx::FunctionHandler& a_clicked)
	{
		const RepairHint::Spec spec{ "Pip-Boy inspect"sv, RepairHint::ON_T, MARK, a_clicked };
		return RepairHint::Placed(a_menu, a_hint, spec);
	}

	void Show(RE::ExamineMenu& a_menu, Value& a_hint, Roles::Bars::Hints& a_bar, std::string_view a_word, bool a_shown, bool a_enabled)
	{
		RepairHint::Write(a_hint, a_word, a_shown, a_enabled);
		hxef::Flash::Set(a_menu.menuObj, "allowRepair"sv, Value(a_shown));
		GiveWay(a_menu, a_bar, a_shown);
		hxef::Flash::Call(a_menu.menuObj, "UpdateButtons");
	}

	void Withdraw(RE::ExamineMenu& a_menu, Value& a_hint)
	{
		if (a_hint.IsObject()) {
			hxef::Flash::Set(a_hint, "ButtonVisible"sv, Value(false));
			if (auto bar = Roles::Bars::InUse(a_menu, a_hint)) {
				GiveWay(a_menu, *bar, false);
			}
		}
		hxef::Flash::Set(a_menu.menuObj, "allowRepair"sv, Value(false));
		hxef::Flash::Call(a_menu.menuObj, "UpdateButtons");
	}

	void ForgetRename()
	{
		g_renamer.hidden.reset();
	}
}
