#pragma once

#include "hxef/Flash.h"
#include "hxef/Plugin.h"

#include <optional>
#include <string>
#include <string_view>

// Finds the parts of whatever movie draws a menu, by the job each part does:
// the clip the engine holds, then vanilla's place, and for button bars a walk.
// Each has to pass the part's test, and a miss comes back empty. Nothing here
// keeps a Value past the call, since a menu can close before the next frame.
namespace Roles
{
	using Value = Scaleform::GFx::Value;

	// A movie loaded. Forgets the found and noted lines of the last movie with
	// this file name. hxef::Movies calls it before the features.
	void OnMovieLoaded(Scaleform::GFx::Movie& a_movie, std::string_view a_file);

	// A movie's file name for a line and a key, HUDMenu.swf, or "a menu
	// movie" when the game gives none.
	[[nodiscard]] std::string_view MovieName(std::string_view a_file);

	// Whether a clip is on screen: its own visible and alpha above 0, never a
	// parent's, and its bounds on the stage meeting the frame the screen
	// shows, which also catches a parent moved off. Asked only of parts NEC
	// follows into place.
	[[nodiscard]] bool OnScreen(Scaleform::GFx::Movie& a_movie, Value& a_clip);

	// The bounds half of OnScreen, for a part whose visible NEC wrote itself.
	[[nodiscard]] bool InFrame(Scaleform::GFx::Movie& a_movie, Value& a_clip);

	using hxef::Flash::Box;

	// A box in a trace line, "12.0,3.5 to 80.0,9.5", its left, top, right
	// and bottom.
	[[nodiscard]] std::string BoxSaid(const Box& a_box);

	// A clip's bounds in a_space's units. Nothing for a clip outside the
	// display list, with no size or with bounds that are not numbers.
	[[nodiscard]] std::optional<Box> BoundsIn(Value& a_clip, Value& a_space);

	// The frame the screen shows, in a clip's units. Nothing when the clip is
	// turned on the screen, since a box cannot hold a turned frame.
	[[nodiscard]] std::optional<Box> FrameIn(Scaleform::GFx::Movie& a_movie, Value& a_clip);

	using hxef::Flash::Point;

	// A point in a clip's units on the stage, or back. Nothing when the movie
	// refuses it.
	[[nodiscard]] std::optional<Point> ToStage(Scaleform::GFx::Movie& a_movie, Value& a_clip, const Point& a_point);
	[[nodiscard]] std::optional<Point> FromStage(Scaleform::GFx::Movie& a_movie, Value& a_clip, const Point& a_point);

	// One trace line per movie load and part, saying how it was found: through
	// the engine, at vanilla's place, by a walk or by a Conventions method.
	void Found(Scaleform::GFx::Movie& a_movie, std::string_view a_part, std::string_view a_how);

	// One trace line per movie load and part for a miss that may not last,
	// saying what the player sees instead.
	void Noted(Scaleform::GFx::Movie& a_movie, std::string_view a_part, std::string_view a_effect);

	// Has a_menuObj scan its list columns again at the next list update,
	// where it answers a mode member of Conventions.h with a number: the
	// member is written back with the value it holds. True when a movie took
	// it. A repair NEC presses itself asks this first, as the movie's own
	// press does, so the stack's columns show its new condition.
	bool AskListScan(Value& a_menuObj);

	// One NEC.log warning per movie file and part for a miss that lasts: a bar
	// after its retry, a container or barter screen with no card, a card
	// redrawn with no CND row, a card with 2, and a HUD with no ammo counter.
	// Says what is missing and what the player sees. The same miss again goes
	// to the trace as Noted does.
	void Missing(Scaleform::GFx::Movie& a_movie, std::string_view a_part, std::string_view a_effect);
}
