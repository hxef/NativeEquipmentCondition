#include "UI/Roles/Hud.h"

#include "UI/Roles/QuickRow.h"

#include "hxef/Flash.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace Roles::Hud
{
	namespace
	{
		// -------------------------------------------------------------------
		// Vanilla's places
		// -------------------------------------------------------------------

		// Where the engine binds its ammo counter as the HUD loads, the path
		// _root.RightMeters_mc.AmmoCount_mc. The counter reads its 2 numbers
		// off the clip there.
		constexpr const char* METERS_NAME = "RightMeters_mc";
		constexpr const char* COUNTER_NAME = "AmmoCount_mc";

		// The "---" the counter draws between its 2 numbers, a child of it.
		constexpr const char* DIVIDER_NAME = "AmmoLineInstance";

		// The field a quick container row draws its name in.
		constexpr const char* NAME_FIELD = "ItemName_tf";

		// The counter's divider, or a value that is not a display object.
		[[nodiscard]] Value DividerOf(Value& a_counter)
		{
			Value divider;
			if (a_counter.IsDisplayObject()) {
				a_counter.GetMember(DIVIDER_NAME, &divider);
			}
			return divider;
		}

		// A clip's own visible, or nothing when it reads as neither true nor
		// false.
		[[nodiscard]] std::optional<bool> VisibleOf(Value& a_clip)
		{
			Value visible;
			if (!a_clip.IsDisplayObject() || !a_clip.GetMember("visible"sv, &visible) || !visible.IsBoolean()) {
				return std::nullopt;
			}
			return visible.GetBoolean();
		}

		[[nodiscard]] bool IsText(Value& a_clip)
		{
			Value text;
			return a_clip.GetMember("text"sv, &text) && text.IsString();
		}

		// -------------------------------------------------------------------
		// What a part draws
		// -------------------------------------------------------------------

		// The most a line can leave free in its field and still count as
		// filling it.
		constexpr double FILL_LEEWAY = 1.0;

		// How many clips deep a part is walked. Deeper clips count by their
		// bounds.
		constexpr int WALK_DEPTH = 8;

		// Where a text field's text can be, in a_space's units, as Numbers in
		// Hud.h says. A line that leaves room in its field may sit anywhere
		// down it, since a HUD mod may align it to the bottom. A field of 2 or
		// more lines counts down to the end of its last.
		[[nodiscard]] std::optional<Box> TextBox(Value& a_field, Value& a_space, bool a_turned)
		{
			const auto box = BoundsIn(a_field, a_space);
			const auto own = box && !a_turned ? BoundsIn(a_field, a_field) : std::nullopt;
			const auto line = own ? hxef::Flash::FirstLine(a_field) : std::nullopt;
			if (!line) {
				return box;
			}
			const auto across = (box->right - box->left) / (own->right - own->left);
			const auto down = (box->bottom - box->top) / (own->bottom - own->top);
			const auto lines = hxef::Flash::Number(a_field, "numLines"sv) > 1.0;
			const auto height = hxef::Flash::Number(a_field, "textHeight"sv);
			const auto fills = (height + (2.0 * hxef::Flash::FIELD_MARGIN)) * down >= box->bottom - box->top - FILL_LEEWAY;
			const auto inset = hxef::Flash::FIELD_MARGIN * across;
			const auto lowest = fills ? box->top + ((lines ? hxef::Flash::FIELD_MARGIN + height : line->baseline) * down) :
			                            box->bottom - ((hxef::Flash::FIELD_MARGIN + (lines ? 0.0 : line->descent)) * down);
			const Box  text{ box->left + inset, box->top + (line->top * down), box->right - inset, lowest };
			const auto fits = text.left <= text.right && text.top < text.bottom && text.bottom <= box->bottom;
			return fits ? text : box;
		}

		// What a_clip draws, in a_counter's units: a text field by its text, a
		// clip by its children, anything else by its bounds. A clip switched
		// off or faded to 0 draws nothing, an empty field neither unless it
		// draws a background or border, and with a_frame a piece off screen is
		// left out. a_turned says a clip above it is turned against the
		// counter. A container with a text member, such as a label component,
		// counts as a clip.
		[[nodiscard]] std::optional<Box> Drawn(Value& a_clip, Value& a_counter, const std::optional<Box>& a_frame, bool a_turned, int a_depth = WALK_DEPTH)
		{
			if (!(hxef::Flash::Opacity(a_clip) > 0.0)) {
				return std::nullopt;
			}
			const auto turned = a_turned || hxef::Flash::Number(a_clip, "rotation"sv) != 0.0;
			const auto text = IsText(a_clip) && !hxef::Flash::IsAnyNumber(hxef::Flash::Member(a_clip, "numChildren"sv));
			if (!text && a_depth > 0 && hxef::Flash::Number(a_clip, "numChildren"sv) > 0.0) {
				std::optional<Box> pieces;
				for (auto& child : hxef::Flash::Children(a_clip)) {
					if (const auto own = Drawn(child, a_counter, a_frame, turned, a_depth - 1)) {
						pieces = pieces ? pieces->With(*own) : *own;
					}
				}
				return pieces;
			}
			const auto empty = text && hxef::Flash::String(a_clip, "text"sv).empty();
			const auto box = !text || (empty && (hxef::Flash::Bool(a_clip, "background"sv) || hxef::Flash::Bool(a_clip, "border"sv))) ? BoundsIn(a_clip, a_counter) :
			                 (empty ? std::nullopt : TextBox(a_clip, a_counter, turned));
			return box && (!a_frame || a_frame->Meets(*box)) ? box : std::nullopt;
		}
	}

	// -------------------------------------------------------------------
	// The ammo counter
	// -------------------------------------------------------------------

	std::optional<Value> AmmoCounter(Scaleform::GFx::Movie& a_movie, const Value& a_inHud)
	{
		// A counter taken off the HUD keeps its path but has no parent.
		const auto meters = hxef::Flash::Member(hxef::Flash::Member(a_inHud, "root"sv), METERS_NAME);
		auto       counter = hxef::Flash::Member(meters, COUNTER_NAME);
		Value      parent;
		if (!counter.IsDisplayObject() || !counter.GetMember("parent"sv, &parent) || !parent.IsDisplayObject()) {
			return std::nullopt;
		}
		Found(a_movie, "ammo counter"sv, "where the engine binds it"sv);
		return counter;
	}

	// -------------------------------------------------------------------
	// The divider
	// -------------------------------------------------------------------

	std::optional<DividerShape> Divider(Scaleform::GFx::Movie& a_movie, Value& a_counter, std::optional<bool> a_ownVisible)
	{
		auto divider = DividerOf(a_counter);
		if (!divider.IsDisplayObject()) {
			return std::nullopt;
		}

		// NEC writes true only to give back the movie's own, so a true is the
		// movie's own.
		const auto shown = VisibleOf(divider).value_or(true) || a_ownVisible.value_or(false);
		const auto alpha = hxef::Flash::Number(divider, "alpha"sv);
		if (!shown || !(alpha > 0.0) || !InFrame(a_movie, divider)) {
			return std::nullopt;
		}

		// x, y and width are in the counter's units, width the bounds the
		// divider takes there. Its bounds in its own units are its size
		// before its scale and turn.
		const Line place{ hxef::Flash::Number(divider, "x"sv), hxef::Flash::Number(divider, "y"sv), hxef::Flash::Number(divider, "width"sv) };
		const auto box = BoundsIn(divider, a_counter);
		const auto own = BoundsIn(divider, divider);
		if (!std::isfinite(place.x) || !std::isfinite(place.y) || !std::isfinite(place.width) || place.width <= 0.0 || !box || !own) {
			return std::nullopt;
		}
		constexpr double TWIPS_PER_PIXEL = 20.0;
		const auto length = (own->right - own->left) * std::abs(hxef::Flash::Number(divider, "scaleX"sv));
		const auto thick = std::round((own->bottom - own->top) * std::abs(hxef::Flash::Number(divider, "scaleY"sv)) * TWIPS_PER_PIXEL) / TWIPS_PER_PIXEL;
		const auto turn = hxef::Flash::Number(divider, "rotation"sv);
		if (!(length > 0.0) || !(thick > 0.0) || !std::isfinite(length) || !std::isfinite(thick) || !std::isfinite(turn)) {
			return std::nullopt;
		}
		Found(a_movie, "ammo divider"sv, "at vanilla's place"sv);
		return DividerShape{ place, *box, length, thick, turn };
	}

	void Cover(Value& a_counter, bool a_covered, std::optional<bool>& a_ownVisible)
	{
		auto       divider = DividerOf(a_counter);
		const auto shown = VisibleOf(divider);
		if (!shown) {
			a_ownVisible.reset();
			return;
		}

		// A true while covered was written by the movie since, so it is the
		// movie's own and is given back later.
		if (a_covered) {
			if (!a_ownVisible || *shown) {
				a_ownVisible = *shown;
			}
			if (*shown) {
				hxef::Flash::Set(divider, "visible"sv, Value(false));
			}
			return;
		}
		if (a_ownVisible) {
			if (*shown != *a_ownVisible) {
				hxef::Flash::Set(divider, "visible"sv, Value(*a_ownVisible));
			}
			a_ownVisible.reset();
		}
	}

	// -------------------------------------------------------------------
	// Around the counter
	// -------------------------------------------------------------------

	std::vector<Part> Numbers(Value& a_counter)
	{
		std::vector<Part> numbers;
		for (auto& child : hxef::Flash::Children(a_counter)) {
			const auto box = IsText(child) ? TextBox(child, a_counter, hxef::Flash::Number(child, "rotation"sv) != 0.0) : std::nullopt;
			if (box) {
				numbers.push_back(Part{ hxef::Flash::String(child, "name"sv), *box, hxef::Flash::Opacity(child) > 0.0 });
			}
		}
		return numbers;
	}

	std::vector<Part> Beside(Value& a_counter, const Value& a_ours, const std::optional<Box>& a_frame)
	{
		std::vector<Part> parts;
		Value             parent;
		if (!a_counter.IsDisplayObject() || !a_counter.GetMember("parent"sv, &parent) || !parent.IsDisplayObject()) {
			return parts;
		}

		// The counter and NEC's own readout are left out by name, as
		// TextStart tells clips apart. A part beside a turned counter is
		// turned against it.
		const auto counter = hxef::Flash::String(a_counter, "name"sv);
		const auto ours = hxef::Flash::String(a_ours, "name"sv);
		const auto turned = hxef::Flash::Number(a_counter, "rotation"sv) != 0.0;
		for (auto& child : hxef::Flash::Children(parent)) {
			auto name = hxef::Flash::String(child, "name"sv);
			if (name == counter || name == ours) {
				continue;
			}
			if (const auto drawn = Drawn(child, a_counter, a_frame, turned)) {
				parts.push_back(Part{ std::move(name), *drawn });
			}
		}
		return parts;
	}

	std::vector<Part> Inside(Value& a_counter, const std::optional<Box>& a_frame)
	{
		std::vector<Part> parts;
		for (auto& child : hxef::Flash::Children(a_counter)) {
			auto name = hxef::Flash::String(child, "name"sv);
			if (name == DIVIDER_NAME || IsText(child)) {
				continue;
			}
			if (const auto drawn = Drawn(child, a_counter, a_frame, false)) {
				parts.push_back(Part{ std::move(name), *drawn });
			}
		}
		return parts;
	}

	std::optional<hxef::Flash::Tint> DividerTint(Value& a_counter)
	{
		const auto counter = hxef::Flash::TintOf(a_counter);
		if (!counter) {
			return std::nullopt;
		}
		const auto divider = hxef::Flash::TintOf(DividerOf(a_counter));
		return divider ? counter->Over(*divider) : *counter;
	}

	// -------------------------------------------------------------------
	// A quick container row's text
	// -------------------------------------------------------------------

	namespace
	{
		// How close a part's right edge sits to the name's start to count as
		// placed against it.
		constexpr double AGAINST = 4.0;

		// Where a text field's first line starts and ends, in its parent's
		// units and without the margin, as TextEnd in Hud.h says. Nothing for
		// a clip that is no text field, or that shows no text unless a_empty.
		// It reads the line itself, since hxef::Flash::FirstLine adds the margin and
		// drops a line with no height, which an empty name may have.
		struct Span
		{
			double start = 0.0;
			double end = 0.0;
		};

		[[nodiscard]] std::optional<Span> SpanOf(Value& a_field, bool a_empty = false)
		{
			Value       text;
			Value       metrics;
			const Value line{ 0 };
			if (!a_field.IsDisplayObject() || !a_field.GetMember("text"sv, &text) || !text.IsString() || (!a_empty && !*text.GetString()) ||
				!a_field.Invoke("getLineMetrics", &metrics, &line, 1) || !metrics.IsObject()) {
				return std::nullopt;
			}
			const auto start = hxef::Flash::Number(a_field, "x"sv) + hxef::Flash::Number(metrics, "x"sv);
			const auto end = start + hxef::Flash::Number(metrics, "width"sv);
			if (!std::isfinite(start) || !std::isfinite(end)) {
				return std::nullopt;
			}
			return Span{ start, end };
		}

		[[nodiscard]] bool Shows(const Value& a_clip)
		{
			return a_clip.IsDisplayObject() && hxef::Flash::Opacity(a_clip) > 0.0;
		}

		// A clip's right edge in a_space's units. One that holds others goes by
		// its shown children, since it may keep hidden ones of other widths.
		[[nodiscard]] std::optional<double> RightEdge(Value& a_clip, Value& a_space)
		{
			if (hxef::Flash::Number(a_clip, "numChildren"sv) > 0.0) {
				std::optional<double> right;
				for (auto& child : hxef::Flash::Children(a_clip)) {
					const auto edge = Shows(child) ? RightEdge(child, a_space) : std::nullopt;
					if (edge) {
						right = std::max(right.value_or(*edge), *edge);
					}
				}
				return right;
			}
			Value bounds;
			if (!a_clip.IsDisplayObject() || !a_clip.Invoke("getBounds", &bounds, &a_space, 1) || !bounds.IsObject()) {
				return std::nullopt;
			}
			const auto right = hxef::Flash::Number(bounds, "x"sv) + hxef::Flash::Number(bounds, "width"sv);
			return std::isfinite(right) ? std::optional{ right } : std::nullopt;
		}
	}

	std::optional<double> TextEnd(Scaleform::GFx::Movie& a_movie, Value& a_row)
	{
		std::optional<double> end;
		auto                  others = false;
		for (auto& child : hxef::Flash::Children(a_row)) {
			const auto span = QuickRow::OfName(a_row, child) ? SpanOf(child) : std::nullopt;
			if (span && OnScreen(a_movie, child)) {
				end = std::max(end.value_or(span->end), span->end);
				others = others || hxef::Flash::String(child, "name"sv) != NAME_FIELD;
			}
		}

		// An item with an empty name still ends where vanilla's name field
		// puts its empty line.
		if (!end) {
			auto       field = hxef::Flash::Child(a_row, NAME_FIELD);
			const auto span = SpanOf(field, true);
			if (span && OnScreen(a_movie, field)) {
				end = span->end;
			}
		}
		if (end) {
			if (others) {
				Found(a_movie, "quick container name in other text fields"sv, "by a walk over the row"sv);
			} else {
				Found(a_movie, "quick container name's end"sv, "at vanilla's place"sv);
			}
		}
		return end;
	}

	std::optional<Start> TextStart(Scaleform::GFx::Movie& a_movie, Value& a_row, Value& a_name, const Value& a_ours)
	{
		const auto span = SpanOf(a_name);
		if (!span || !OnScreen(a_movie, a_name)) {
			return std::nullopt;
		}

		// Children are told apart by name, since a Value cannot say whether
		// it holds the same clip as another.
		const auto name = hxef::Flash::String(a_name, "name"sv);
		const auto ours = hxef::Flash::String(a_ours, "name"sv);
		Start      start{ span->start, {} };
		for (auto& child : hxef::Flash::Children(a_row)) {
			const auto own = hxef::Flash::String(child, "name"sv);
			if (!Shows(child) || own == name || own == ours) {
				continue;
			}
			const auto right = RightEdge(child, a_row);
			if (right && std::abs(*right - start.x) <= AGAINST) {
				start.against.push_back(child);
			}
		}
		if (!start.against.empty()) {
			Found(a_movie, "part placed against a quick container name"sv, "by its right edge"sv);
		}
		return start;
	}
}
