#include "UI/Hud/HudParts/HudParts.h"

#include "hxef/Flash.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <format>
#include <string>

namespace HudParts
{
	void SetStyledText(Value& a_field, std::string_view a_text, std::int32_t a_size)
	{
		const auto html = std::format(R"(<font face="{:s}" size="{}" color="#FFFFFF">{:s}</font>)", FONT_NAME, a_size,
			hxef::Flash::HtmlEscaped(a_text));
		a_field.SetMember("htmlText"sv, Value(std::string_view{ html }));
	}

	std::string Translated(Value& a_field, const char* a_key)
	{
		a_field.SetMember("text"sv, Value(a_key));
		return hxef::Flash::String(a_field, "text"sv);
	}

	void SetTranslatedText(Value& a_field, const char* a_key, std::int32_t a_size)
	{
		SetStyledText(a_field, Translated(a_field, a_key), a_size);
	}

	void PutBox(Value& a_box, double a_x, double a_y, double a_width, double a_height)
	{
		a_box.SetMember("x"sv, Value(a_x));
		a_box.SetMember("y"sv, Value(a_y));
		a_box.SetMember("scaleX"sv, Value(std::max(a_width, 0.0)));
		a_box.SetMember("scaleY"sv, Value(std::max(a_height, 0.0)));
	}

	bool AddBox(Scaleform::GFx::Movie& a_movie, Value& a_parent, const char* a_name)
	{
		Value box;
		a_movie.CreateObject(&box, "flash.display.Sprite");
		if (!box.IsDisplayObject()) {
			return false;
		}

		Value graphics;
		if (!box.GetMember("graphics"sv, &graphics) ||
			!graphics.Invoke("beginFill", std::array{ Value(0xFFFFFF), Value(1.0) }) ||
			!graphics.Invoke("drawRect", std::array{ Value(0.0), Value(0.0), Value(1.0), Value(1.0) }) ||
			!graphics.Invoke("endFill")) {
			return false;
		}

		box.SetMember("name"sv, Value(a_name));
		return a_parent.Invoke("addChild", std::array{ box });
	}

	bool AddNotches(Scaleform::GFx::Movie& a_movie, Value& a_parent, const char* a_name, double a_deep)
	{
		// Black stays black under the HUD colour, as the quick container's
		// black text on its highlighted row shows, and under the Pip-Boy's
		// tint, so the notches look dark on any world.
		constexpr std::uint32_t BLACK = 0x000000;

		Value box;
		a_movie.CreateObject(&box, "flash.display.Sprite");
		if (!box.IsDisplayObject()) {
			return false;
		}

		// 2 triangles in 1 fill, tips toward the middle. They never overlap,
		// since shapes that overlap in 1 fill cut holes in each other. MCM's
		// own movie fills its scroll arrows with moveTo and lineTo too, on OG
		// and AE.
		Value      graphics;
		const auto to = [&](const char* a_how, double a_x, double a_y) {
			return graphics.Invoke(a_how, std::array{ Value(a_x), Value(a_y) });
		};
		if (!box.GetMember("graphics"sv, &graphics) ||
			!graphics.Invoke("beginFill", std::array{ Value(BLACK), Value(1.0) }) ||
			!to("moveTo", 0.0, 0.0) || !to("lineTo", 1.0, 0.0) || !to("lineTo", 0.5, a_deep) || !to("lineTo", 0.0, 0.0) ||
			!to("moveTo", 0.0, 1.0) || !to("lineTo", 0.5, 1.0 - a_deep) || !to("lineTo", 1.0, 1.0) || !to("lineTo", 0.0, 1.0) ||
			!graphics.Invoke("endFill")) {
			return false;
		}

		box.SetMember("name"sv, Value(a_name));
		return a_parent.Invoke("addChild", std::array{ box });
	}

	bool HearFrames(Scaleform::GFx::Movie& a_movie, Value& a_clip, Scaleform::GFx::FunctionHandler& a_handler)
	{
		Value listener;
		a_movie.CreateFunction(&listener, &a_handler);
		return a_clip.Invoke("addEventListener", std::array{ Value("enterFrame"), listener });
	}

	bool AddField(Scaleform::GFx::Movie& a_movie, Value& a_parent, const char* a_name)
	{
		Value field;
		a_movie.CreateObject(&field, "flash.text.TextField");
		if (!field.IsDisplayObject()) {
			return false;
		}

		field.SetMember("name"sv, Value(a_name));

		// The HUD font lives in the engine's font library, which is what
		// embedFonts asks for.
		field.SetMember("embedFonts"sv, Value(true));
		field.SetMember("selectable"sv, Value(false));
		field.SetMember("mouseEnabled"sv, Value(false));
		field.SetMember("autoSize"sv, Value("left"));
		return a_parent.Invoke("addChild", std::array{ field });
	}
}
