#include "UI/Repair/Workbench/OwnKey.h"

#include "Condition/Condition.h"
#include "Core/Settings/Settings.h"
#include "Core/Text/Text.h"
#include "Core/TraceLog/TraceLog.h"
#include "UI/Repair/RepairHint.h"
#include "UI/Repair/Workbench/Bench.h"
#include "UI/Repair/Workbench/Inspect.h"
#include "UI/Repair/Workbench/Label.h"
#include "UI/Roles/Roles.h"

#include "hxef/Flash.h"

#include <cstdint>
#include <format>
#include <span>
#include <string>
#include <string_view>
#include <utility>

namespace Workbench::OwnKey
{
	namespace
	{
		using Scaleform::GFx::Value;

		// -------------------------------------------------------------------
		// The hint and the bench's state
		// -------------------------------------------------------------------

		// The member NEC's hint at the bench carries, see RepairHint.h. The
		// word cannot find it, since the bench list holds vanilla's hidden
		// REPAIR hint too.
		constexpr std::string_view MARK = "NECBenchRepair"sv;

		// The frames after the hint first joins a bar during which it is put
		// back each frame: about 3 s at 60 frames a second, as long as the
		// trader's watch, see VendorRepair/Retry.h. A UI replacer can build
		// its lists again once its own settings load.
		constexpr std::uint32_t WATCH_FRAMES = 180;

		// Where REPAIR and MEND sit at this bench.
		enum class Way
		{
			kWaiting,  // no bar took the hint yet
			kOwn,      // the hint joined a bar
			kShared,   // given up, on the RENAME key until the bench closes
		};

		// Why a bench gave up, each said in NEC.log once per game start.
		enum class Why : std::uint32_t
		{
			kNoBar,
			kNoRename,
			kRefused,
			kTotal,
		};

		// Plain C++ only, since the movie keeps no member NEC adds. Forget
		// resets it for each new bench.
		Way           g_way = Way::kWaiting;
		std::uint32_t g_frames = 0;      // frames with a stack waited for a bar
		std::uint32_t g_watch = 0;       // frames of the watch left
		bool          g_moved = false;   // the highlight moved since the last decision
		bool          g_pending = false; // the hint is off every bar, so each frame decides

		// What NEC.log said this game start.
		bool g_ownSaid = false;
		bool g_whySaid[std::to_underlying(Why::kTotal)]{};

		// Called by a bar's list once for each hint, to see whether it holds
		// vanilla's RENAME. Of the lists the bar draws at a weapons or armor
		// bench, only the bench's item list holds it.
		class RenameSeen final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				seen = seen || (a_params.argCount >= 1 && hxef::Flash::String(a_params.args[0], "ButtonText"sv) == RepairHint::RENAME_WORD);
			}

			bool seen = false;
		};

		// Both live as long as the plugin, see hxef/Flash.h.
		RepairHint::Clicked g_clicked{ [] {
			if (auto* menu = OpenBench(); menu && !menu->inspectMode) {
				Press(*menu, false);
			}
		} };
		RenameSeen g_renameSeen;

		// Whether a_list is the bench's item list, the one holding RENAME.
		bool HoldsRename(Value& a_list)
		{
			auto* const menu = OpenBench();
			if (!menu || !menu->uiMovie) {
				return false;
			}
			g_renameSeen.seen = false;
			Value visit;
			menu->uiMovie->CreateFunction(&visit, &g_renameSeen);
			hxef::Flash::Call(a_list, "forEach", std::span{ &visit, 1 });
			return g_renameSeen.seen;
		}

		const RepairHint::Spec SPEC{ "Workbench"sv, RepairHint::ON_C, MARK, g_clicked, HoldsRename };

		// -------------------------------------------------------------------
		// Giving up and deciding
		// -------------------------------------------------------------------

		// The way out where no bar takes the hint: the flag goes up for the
		// stack highlighted and the movie redraws its buttons once, since it
		// reads the flag only then. From here the highlight writes it, see
		// Announce.
		void GiveUp(RE::ExamineMenu& a_menu, Why a_why)
		{
			g_way = Way::kShared;
			g_pending = false;
			if (auto hint = RepairHint::Find(a_menu, MARK); hint.IsObject()) {
				hxef::Flash::Set(hint, "ButtonVisible"sv, Value(false));
			}
			Announce(&a_menu, Selected(&a_menu));
			hxef::Flash::Call(a_menu.menuObj, "UpdateButtons");

			const auto why = a_why == Why::kNoBar ?
			                     std::format("no button bar took NEC's REPAIR within {:d} frames", RepairHint::MOST_FRAMES) :
			                     std::string{ a_why == Why::kNoRename ? "its button bar holds no RENAME" : "its movie would not take NEC's REPAIR" };
			Trace::Line("menu", "Workbench gives REPAIR the RENAME key, since {:s}", why);
			if (!std::exchange(g_whySaid[std::to_underlying(a_why)], true)) {
				REX::INFO("A workbench keeps REPAIR and MEND on the RENAME key, since {:s}.", why);
			}
		}

		// Puts the hint on the bar and writes it for the stack highlighted,
		// or counts a frame with no bar. a_moved says the trace may tell.
		void Decide(RE::ExamineMenu& a_menu, bool a_moved)
		{
			const auto selection = Selected(&a_menu);
			if (!selection.object) {
				// A row NEC gives no condition, or none highlighted.
				if (auto hint = RepairHint::Find(a_menu, MARK); hint.IsObject() && RepairHint::Write(hint, REPAIR_WORD, false, false) && a_moved) {
					Trace::Line("menu", "Workbench hides REPAIR on {:s}, since no row with a condition is highlighted", RepairHint::ON_C.event);
				}
				return;
			}
			auto                  hint = RepairHint::Find(a_menu, MARK);
			RepairHint::Placing how{};
			const auto            bar = RepairHint::Placed(a_menu, hint, SPEC, &how);
			if (!bar) {
				if (how == RepairHint::Placing::kRefused) {
					GiveUp(a_menu, Why::kRefused);
					return;
				}
				// Once the hint joined, a bar without RENAME draws another
				// mode's list, such as the mod slots, and counts for nothing.
				g_pending = how == RepairHint::Placing::kNoBar || g_way == Way::kWaiting;
				if (g_pending && ++g_frames >= RepairHint::MOST_FRAMES) {
					GiveUp(a_menu, how == RepairHint::Placing::kNoBar ? Why::kNoBar : Why::kNoRename);
				}
				return;
			}
			g_frames = 0;
			g_pending = false;
			if (g_way == Way::kWaiting) {
				g_way = Way::kOwn;
				g_watch = WATCH_FRAMES;
				if (!std::exchange(g_ownSaid, true)) {
					REX::INFO("A workbench shows REPAIR and MEND on a key of their own, C or LB on a gamepad, so T stays RENAME.");
				}
			}

			const bool shown = selection.Worn();
			const bool mend = selection.Trifling();
			const auto changed = RepairHint::Write(hint, mend ? Text::MendButton() : std::string{ REPAIR_WORD }, shown, shown);
			if (a_moved && changed) {
				Trace::Line("menu", "Workbench {:s} {:s} on {:s} for {:s} at {:s}%", shown ? "shows" : "hides",
					mend ? "MEND" : "REPAIR", RepairHint::ON_C.event, selection.Name(), Condition::TenthText(selection.tenths));
			}
		}

		// Whether the player types in a text box: the control map's count of
		// text entries, which sees any box that turns text entry on, a UI
		// replacer's search among them, the menu's own rename flags, the
		// movie's, and the stage's focus on a text field that takes typing.
		[[nodiscard]] bool Typing(RE::ExamineMenu& a_menu)
		{
			const auto* controls = RE::ControlMap::GetSingleton();
			if (!controls || controls->byTextEntryCount > 0 || a_menu.textEntry || a_menu.virtualKeyboardPendingEvt ||
				hxef::Flash::Bool(a_menu.menuObj, "enteringText"sv)) {
				return true;
			}
			const auto focus = hxef::Flash::Member(hxef::Flash::Member(a_menu.menuObj, "stage"sv), "focus"sv);
			return hxef::Flash::String(focus, "type"sv) == "input";
		}
	}

	void Say(bool a_keyed)
	{
		if (!a_keyed) {
			REX::INFO("Workbenches keep REPAIR and MEND on the RENAME key, since the inspect key place is left to another mod.");
		} else if (Settings::bRepairOnRenameKey.GetValue()) {
			REX::INFO("Workbenches keep REPAIR and MEND on the RENAME key, since bRepairOnRenameKey is true.");
		} else {
			REX::INFO("Workbenches show REPAIR and MEND on a key of their own, C or LB on a gamepad, where the button bar takes it, else on the RENAME key.");
		}
	}

	void Forget()
	{
		g_way = Way::kWaiting;
		g_frames = 0;
		g_watch = 0;
		g_moved = false;
		g_pending = false;
	}

	bool SharedKey()
	{
		return Settings::bRepairOnRenameKey.GetValue() || !Inspect::KeyLive() || g_way == Way::kShared;
	}

	void Moved()
	{
		g_moved = true;
	}

	void OnFrame(Scaleform::GFx::Movie& a_movie)
	{
		if (!g_moved && !g_pending && g_watch == 0) {
			return;
		}
		auto* const menu = OpenBench();
		if (!menu || menu->uiMovie.get() != &a_movie || menu->inspectMode || !BenchRepairs() || SharedKey()) {
			return;
		}
		if (g_watch > 0) {
			g_watch--;
		}
		Decide(*menu, std::exchange(g_moved, false));
	}

	bool Takes(RE::ExamineMenu& a_menu)
	{
		if (a_menu.inspectMode || g_way != Way::kOwn || !BenchRepairs() || SharedKey() || Typing(a_menu) || BoxUp()) {
			return false;
		}
		const auto hint = RepairHint::Find(a_menu, MARK);
		if (!hxef::Flash::Bool(hint, "ButtonVisible"sv)) {
			return false;
		}
		// A bar of the movie's own can be hidden, as FallUI Workbench hides
		// its main bar while its search is typed in. The engine's bar is
		// drawn by another menu, so its clip here never shows.
		const auto bar = Roles::Bars::InUse(a_menu, hint);
		return bar && bar->ours && (!bar->convention || hxef::Flash::Opacity(bar->bar) > 0.0);
	}

	void Press(RE::ExamineMenu& a_menu, bool a_byKey)
	{
		if (a_menu.inspectMode || !BenchRepairs() || SharedKey() || Typing(a_menu)) {
			return;
		}
		Decide(a_menu, false);
		const auto hint = RepairHint::Find(a_menu, MARK);
		if (!hxef::Flash::Bool(hint, "ButtonVisible"sv)) {
			return;
		}
		if (BoxUp()) {
			Trace::Line("menu", "Workbench ignored a press of REPAIR while a box is open");
			return;
		}
		Trace::Line("menu", "Workbench REPAIR hint pressed by {:s}", a_byKey ? "the key LShoulder" : "a click");
		// The movie's own press asks for a fresh scan of its list columns
		// before the repair, and this press never passes it.
		if (Roles::AskListScan(a_menu.menuObj)) {
			Trace::Line("menu", "Workbench asked the bench's movie to scan its list again");
		}
		BenchPress(&a_menu, Selected(&a_menu));
	}
}
