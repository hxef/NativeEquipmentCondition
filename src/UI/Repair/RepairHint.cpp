#include "UI/Repair/RepairHint.h"

#include "Core/TraceLog/TraceLog.h"

#include "hxef/Events.h"
#include "hxef/Flash.h"

#include <array>
#include <cstdint>
#include <string>
#include <utility>

namespace RepairHint
{
	namespace
	{
		// The class vanilla builds its hints from, and the place on the bar
		// it gives each, 1 for its own hints.
		constexpr const char*   HINT_CLASS = "Shared.AS3.BSButtonHintData";
		constexpr std::uint32_t HINT_JUSTIFY = 1;

		// Called by a bar's list once for each hint. Keeps the first one
		// carrying the mark.
		class Finder final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				if (!found.IsObject() && a_params.argCount >= 1 && hxef::Flash::Bool(a_params.args[0], mark)) {
					found = a_params.args[0];
				}
			}

			std::string mark;
			Value       found;
		};

		// Lives as long as the plugin, see hxef/Flash.h.
		Finder g_finder;
	}

	void Clicked::Call(const Params&)
	{
		hxef::Events::Later(press);
	}

	Value Build(Scaleform::GFx::Movie& a_movie, const Key& a_key, Scaleform::GFx::FunctionHandler& a_clicked, std::string_view a_mark)
	{
		// The same 6 values vanilla passes for its own hints. The click
		// handler is written over afterwards.
		const std::array<Value, 6> made{
			Value(REPAIR_WORD),
			Value(a_key.letter),
			Value(a_key.psn),
			Value(a_key.xenon),
			Value(HINT_JUSTIFY),
			Value(nullptr),
		};
		Value hint;
		a_movie.CreateObject(&hint, HINT_CLASS, made.data(), static_cast<std::uint32_t>(made.size()));
		if (!hint.IsObject()) {
			return {};
		}
		Value clicked;
		a_movie.CreateFunction(&clicked, &a_clicked);
		hxef::Flash::Set(hint, "onTextClick"sv, clicked);
		hxef::Flash::Set(hint, "ButtonVisible"sv, Value(false));

		// A mark that does not read back would let every search miss the
		// hint and build another.
		if (!a_mark.empty() && (!hxef::Flash::Set(hint, a_mark, Value(true)) || !hxef::Flash::Bool(hint, a_mark))) {
			return {};
		}
		return hint;
	}

	Value Find(RE::GameMenuBase& a_menu, std::string_view a_mark)
	{
		g_finder.mark = a_mark;
		Roles::Bars::ForEach(a_menu, g_finder);
		return std::exchange(g_finder.found, Value{});
	}

	std::optional<Roles::Bars::Hints> Placed(RE::GameMenuBase& a_menu, Value& a_hint, const Spec& a_spec, Placing* a_how)
	{
		const auto say = [&](Placing a_placing) {
			if (a_how) {
				*a_how = a_placing;
			}
		};
		if (!a_menu.uiMovie) {
			say(Placing::kNoBar);
			return std::nullopt;
		}
		if (!a_hint.IsObject()) {
			// A bar's list the screen leaves out gets no hint, which would
			// only be built to be let go, each frame of a watch.
			if (auto bar = a_spec.takes ? Roles::Bars::InUse(a_menu, a_hint) : std::nullopt; bar && !a_spec.takes(bar->list)) {
				say(Placing::kNotTaken);
				return std::nullopt;
			}
			a_hint = Build(*a_menu.uiMovie, a_spec.key, a_spec.clicked, a_spec.mark);
			if (!a_hint.IsObject()) {
				say(Placing::kRefused);
				return std::nullopt;
			}
		}

		auto bar = Roles::Bars::InUse(a_menu, a_hint);
		if (!bar) {
			say(Placing::kNoBar);
			return std::nullopt;
		}
		if (!bar->ours) {
			if (a_spec.takes && !a_spec.takes(bar->list)) {
				say(Placing::kNotTaken);
				return std::nullopt;
			}
			if (!Roles::Bars::Add(*bar, a_hint)) {
				say(Placing::kRefused);
				return std::nullopt;
			}
			Trace::Line("menu", "{:s} adds REPAIR to the bar, keyed to {:s}", a_spec.who, a_spec.key.event);
		}
		say(Placing::kOn);
		return bar;
	}

	bool Write(Value& a_hint, std::string_view a_word, bool a_shown, bool a_enabled)
	{
		const std::string word{ a_word };
		const bool        changed = hxef::Flash::String(a_hint, "ButtonText"sv) != word ||
		                     hxef::Flash::Bool(a_hint, "ButtonVisible"sv) != a_shown ||
		                     hxef::Flash::Bool(a_hint, "ButtonEnabled"sv) != a_enabled;
		hxef::Flash::Set(a_hint, "ButtonText"sv, Value(word.c_str()));
		hxef::Flash::Set(a_hint, "ButtonEnabled"sv, Value(a_enabled));
		hxef::Flash::Set(a_hint, "ButtonVisible"sv, Value(a_shown));
		return changed;
	}
}
