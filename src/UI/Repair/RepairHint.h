#pragma once

#include "UI/Roles/Bars.h"

#include "hxef/Plugin.h"

#include <cstdint>
#include <optional>
#include <string_view>

// NEC's own REPAIR hint on a menu's button bar, built as vanilla builds its
// hints, so the bar draws it with vanilla's key letter or pad picture. The
// trader's REPAIR, the bench's own key and REPAIR on the Pip-Boy's inspect
// screen all build theirs here. A hint built with a mark carries a member of
// that name, since the hint class is dynamic in vanilla and in the UI
// replacers NEC knows, and is found again by it on every bar the menu draws.
namespace RepairHint
{
	using Value = Scaleform::GFx::Value;

	// The vanilla words REPAIR and RENAME, which the game translates.
	inline constexpr const char* REPAIR_WORD = "$REPAIR";
	inline constexpr const char* RENAME_WORD = "$RENAME";

	// The frames a screen waits for a bar to take its hint, counted only
	// while a row is highlighted: half a second at 60 frames a second.
	inline constexpr std::uint32_t MOST_FRAMES = 30;

	// The native function a hint calls when clicked. A click is handled
	// inside the movie, where it is not safe to open another menu, so the
	// press runs later as an F4SE task. Each screen keeps 1 for as long as
	// the plugin, see hxef/Flash.h.
	class Clicked final : public Scaleform::GFx::FunctionHandler
	{
	public:
		explicit Clicked(void (*a_press)()) :
			press(a_press)
		{}

		void Call(const Params&) override;

	private:
		void (*press)();
	};

	// A key as vanilla names it for a hint: the keyboard letter, the 2 pad
	// pictures and the user event it sends.
	struct Key
	{
		const char*      letter;
		const char*      psn;
		const char*      xenon;
		std::string_view event;
	};

	// C on a keyboard and LB on a pad, a key the barter screen and the
	// weapons and armor bench list leave alone.
	inline constexpr Key ON_C{ "C", "PSN_L1", "Xenon_L1", "LShoulder"sv };

	// T on a keyboard and Y on a pad, vanilla's own key for REPAIR.
	inline constexpr Key ON_T{ "T", "PSN_Y", "Xenon_Y", "YButton"sv };

	// A hidden REPAIR hint on a_key whose click calls a_clicked, carrying
	// a_mark when given. Undefined when the movie refuses the hint or the
	// mark.
	[[nodiscard]] Value Build(Scaleform::GFx::Movie& a_movie, const Key& a_key, Scaleform::GFx::FunctionHandler& a_clicked,
		std::string_view a_mark = {});

	// The first hint carrying a_mark on a bar a_menu draws, or undefined
	// while it has none. Let go of it before the call that found it returns.
	[[nodiscard]] Value Find(RE::GameMenuBase& a_menu, std::string_view a_mark);

	// What a screen asks for its hint.
	struct Spec
	{
		std::string_view                 who;    // the screen, as the trace names it
		const Key&                       key;
		std::string_view                 mark;
		Scaleform::GFx::FunctionHandler& clicked;
		// Asked of a list before the hint joins it, so a screen can leave
		// out a bar's list of another mode. Nothing takes any list.
		bool (*takes)(Value& a_list) = nullptr;
	};

	// How Placed went.
	enum class Placing
	{
		kOn,        // on the bar a_menu draws
		kNoBar,     // no bar holds a hint to join
		kNotTaken,  // the bar's list fails Spec::takes
		kRefused,   // the movie refused the hint, its mark or the push
	};

	// The bar a_hint is on, after building it hidden while it is undefined
	// and adding it last to the bar a_menu draws, see Roles::Bars::InUse.
	// Nothing while no bar takes it, and a_how says why.
	[[nodiscard]] std::optional<Roles::Bars::Hints> Placed(RE::GameMenuBase& a_menu, Value& a_hint, const Spec& a_spec,
		Placing* a_how = nullptr);

	// Writes a_hint's word, whether it shows and whether it answers. True
	// when any of the 3 changed.
	bool Write(Value& a_hint, std::string_view a_word, bool a_shown, bool a_enabled);
}
