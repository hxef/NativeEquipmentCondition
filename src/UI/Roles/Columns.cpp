#include "UI/Roles/Columns.h"

#include "Core/IniText.h"
#include "Core/TraceLog/TraceLog.h"
#include "UI/Flash.h"
#include "UI/MenuMovies.h"
#include "UI/Roles/Conventions.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <mutex>
#include <optional>
#include <span>
#include <string>

namespace Roles
{
	namespace
	{
		// -------------------------------------------------------------------
		// Finding the keys
		// -------------------------------------------------------------------

		// What a movie answered when its settings class was looked for.
		enum class Shape
		{
			kNone,   // no such class, as in vanilla's movies
			kOther,  // the class is there, a member on the way is not what it should be
			kFound,
		};

		struct Keys
		{
			Shape                       shape = Shape::kNone;
			Value                       settings;  // the class, which also runs the function once loaded
			Value                       holder;    // the object the comma list is a member of
			const Conventions::Columns* convention = nullptr;
		};

		// The class named a_name in the movie's own domain, or nothing. The
		// domain is asked whether it has the class first, since getDefinition
		// throws for a name it lacks.
		[[nodiscard]] std::optional<Value> ClassOf(Scaleform::GFx::Movie& a_movie, const char* a_name)
		{
			auto        domain = Flash::Domain(a_movie);
			const Value name{ a_name };
			Value       has;
			if (!domain.IsObject() || !domain.Invoke("hasDefinition", &has, &name, 1) || !has.IsBoolean() || !has.GetBoolean()) {
				return std::nullopt;
			}
			Value found;
			if (!domain.Invoke("getDefinition", &found, &name, 1) || !found.IsObject()) {
				return std::nullopt;
			}
			return found;
		}

		// The first row of Conventions.h whose class the movie has, walked
		// down to the comma list. The members are read anew at each call,
		// since the movie may swap an object for another when it loads.
		[[nodiscard]] Keys Find(Scaleform::GFx::Movie& a_movie)
		{
			for (const auto& convention : Conventions::COLUMNS) {
				auto settings = ClassOf(a_movie, convention.settings);
				if (!settings) {
					continue;
				}
				const auto config = Flash::Member(*settings, convention.list[0]);
				const auto holder = Flash::Member(config, convention.list[1]);
				if (!holder.IsObject() || !Flash::Member(holder, convention.list[2]).IsString()) {
					return Keys{ .shape = Shape::kOther, .settings = {}, .holder = {}, .convention = nullptr };
				}
				return Keys{ .shape = Shape::kFound, .settings = *settings, .holder = holder, .convention = &convention };
			}
			return Keys{};
		}

		// -------------------------------------------------------------------
		// The row
		// -------------------------------------------------------------------

		// The card row to add, set before the movie gets a function and read
		// by every function it calls, behind 1 lock.
		std::mutex  g_lock;
		std::string g_row;

		void Hold(std::string_view a_row)
		{
			const std::scoped_lock lock{ g_lock };
			g_row = a_row;
		}

		[[nodiscard]] std::string HeldRow()
		{
			const std::scoped_lock lock{ g_lock };
			return g_row;
		}

		// The movie's file name for a line, or a stand in when the game gives
		// none.
		[[nodiscard]] std::string_view NameOf(const Scaleform::GFx::Movie& a_movie)
		{
			const auto file = MenuMovies::FileOf(a_movie);
			return file.empty() ? "a menu movie"sv : file;
		}

		// -------------------------------------------------------------------
		// Adding the row
		// -------------------------------------------------------------------

		// Whether a_list names a_row, split on commas with the spaces around
		// each name trimmed and the case ignored, as the movie reads it.
		[[nodiscard]] bool Names(std::string_view a_list, std::string_view a_row)
		{
			while (true) {
				const auto comma = a_list.find(',');
				if (IniText::SameName(IniText::Trimmed(a_list.substr(0, comma)), a_row)) {
					return true;
				}
				if (comma == std::string_view::npos) {
					return false;
				}
				a_list.remove_prefix(comma + 1);
			}
		}

		// -------------------------------------------------------------------
		// A column of its own
		// -------------------------------------------------------------------

		// The name the movie's own log gives the hook when it fails.
		constexpr const char* HOOK_OWNER = "NEC";

		// The width the movie's lists give a column they pick, 40 at font size
		// 21 times 0.75, rounded, at the size its settings give this menu. So
		// the own column is as wide as the picked one was. 40, the movie's
		// width for an own column, when a size cannot be read.
		[[nodiscard]] double Width(const Keys& a_keys)
		{
			constexpr double FALLBACK = 40.0;
			const auto&      own = a_keys.convention->own;
			const auto       fonts = Flash::Member(Flash::Member(a_keys.settings, a_keys.convention->list[0]), own.fonts[0]);
			const auto       place = Flash::Member(a_keys.settings, own.place[0]);
			const auto       pipboy = Flash::IsAnyNumber(place) && Flash::AsNumber(place) == Flash::Number(a_keys.settings, own.place[1], -1.0);
			const auto       size = Flash::Number(fonts, pipboy ? own.fonts[1] : own.fonts[2]);
			return size > 0.0 && std::isfinite(size) ? std::round(40.0 / 21.0 * size * 0.75) : FALLBACK;
		}

		// Called by the movie for each own column, true when its key is the
		// held row. The convention comes as the function's user data.
		class SameKey final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				const auto* convention = static_cast<const Conventions::Columns*>(a_params.userData);
				if (a_params.retVal && convention) {
					*a_params.retVal = Value(a_params.argCount > 0 && Flash::String(a_params.args[0], convention->own.key) == HeldRow());
				}
			}
		};

		// Called by the movie's lists for every stack, with the stack, its
		// cells and its other card rows. The lists have just made the cell and
		// the sort value of the row's picked column from the card row itself.
		// Both are copied to the own column's key, so it prints and sorts as
		// the picked one did. The first cell copied in a movie load gets a line.
		class Cells final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				const auto* convention = static_cast<const Conventions::Columns*>(a_params.userData);
				if (!convention || a_params.argCount < 2 || !a_params.args[1].IsObject()) {
					return;
				}
				auto&       cells = a_params.args[1];
				const auto& own = convention->own;
				const auto  row = HeldRow();
				if (Copy(cells, own.cell + row, row) && a_params.movie) {
					Found(*a_params.movie, "list cells"sv, "by the movie's own cell keys and copied to CND's own column"sv);
				}
				Copy(cells, own.cell + row + own.sort, row + own.sort);
			}

		private:
			// True when the stack has the cell and the copy is written.
			static bool Copy(Value& a_cells, const std::string& a_from, const std::string& a_to)
			{
				const auto cell = Flash::Member(a_cells, a_from);
				return !cell.IsUndefined() && Flash::Set(a_cells, a_to, cell);
			}
		};

		// Each lives as long as the plugin, see Flash.h.
		SameKey g_sameKey;
		Cells   g_cells;

		// What giving the own column came to.
		enum class Own
		{
			kNone,     // no such class, as in older versions of the movie
			kHeld,     // the shared object lists the column already
			kAdded,
			kRefused,  // a step failed, and nothing that step needed stays added
		};

		// Gives the row an own column in the movie's shared object, which the
		// getter makes if the lists have not yet. Asked only once the comma
		// list names the row, since the column copies the cells that list
		// makes. Its key is the row's text, which takes the row out of the
		// pick. The card keeps its row, since nothing is added to the list
		// of rows the card and the lists skip.
		[[nodiscard]] Own GiveOwn(Scaleform::GFx::Movie& a_movie, const Keys& a_keys, const std::string& a_row)
		{
			const auto& own = a_keys.convention->own;
			const auto  core = ClassOf(a_movie, own.core);
			if (!core) {
				return Own::kNone;
			}
			auto shared = Flash::Member(*core, own.instance);
			auto columns = Flash::Member(shared, own.columns);
			if (!shared.IsObject() || !columns.IsObject()) {
				return Own::kRefused;
			}
			auto* convention = const_cast<void*>(static_cast<const void*>(a_keys.convention));

			// A shared object made anew has no columns, so the check comes
			// first and makes each call safe to repeat. A count the movie
			// cannot give refuses, so no event adds a 2nd column and hook.
			Value test;
			Value same;
			a_movie.CreateFunction(&test, &g_sameKey, convention);
			const auto held = columns.Invoke("filter", &same, &test, 1) ? Flash::Number(same, "length"sv, -1.0) : -1.0;
			if (held != 0.0) {
				return held > 0.0 ? Own::kHeld : Own::kRefused;
			}

			const std::array args{ Value(a_row.c_str()), Value(a_row.c_str()), Value(Width(a_keys)) };
			Value            column;
			a_movie.CreateObject(&column, own.column, args.data(), static_cast<std::uint32_t>(args.size()));
			if (!column.IsObject() || Flash::String(column, own.key) != a_row) {
				return Own::kRefused;
			}

			// The hook goes in before the column. A column with no hook takes
			// the row out of the pick and prints nothing, while a hook with no
			// column only copies cells nothing reads.
			Value cells;
			a_movie.CreateFunction(&cells, &g_cells, convention);
			const std::array hook{ Value(own.hook), cells, Value(HOOK_OWNER) };
			if (!shared.Invoke(own.addHook, hook)) {
				return Own::kRefused;
			}
			if (!columns.Invoke("push", nullptr, &column, 1)) {
				shared.Invoke(own.removeHook, hook);
				return Own::kRefused;
			}
			return Own::kAdded;
		}

		// One line for what giving the own column came to, none when the
		// column was there already. Reads as "PipboyMenu.swf: list columns
		// give $ItemInfo_CND a column of its own, beside the 3 they pick".
		void Report(Scaleform::GFx::Movie& a_movie, Own a_own, std::string_view a_row)
		{
			switch (a_own) {
			case Own::kAdded:
				TraceLog::Line("menu", "{:s}: list columns give {:s} a column of its own, beside the 3 they pick", NameOf(a_movie), a_row);
				break;
			case Own::kNone:
				Noted(a_movie, "list columns of their own"sv, "CND only joins the 3 columns its lists pick"sv);
				break;
			case Own::kRefused:
				Noted(a_movie, "way to add a list column of its own"sv, "CND only joins the 3 columns its lists pick"sv);
				break;
			}
		}

		// -------------------------------------------------------------------
		// The functions the movie calls
		// -------------------------------------------------------------------

		// Called by the movie with no arguments once its settings have
		// loaded, at once when they already have. Adds the row to the comma
		// list unless the list names it already, the player's own keys kept
		// as they are, then gives it an own column.
		class Loaded final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				if (!a_params.movie) {
					return;
				}
				auto keys = Find(*a_params.movie);
				if (keys.shape != Shape::kFound) {
					return;
				}
				const auto row = HeldRow();
				const auto list = Flash::String(keys.holder, keys.convention->list[2]);
				const auto name = NameOf(*a_params.movie);
				if (Names(list, row)) {
					TraceLog::Line("menu", "{:s}: list columns already take {:s}", name, row);
				} else {
					const auto joined = IniText::Trimmed(list).empty() ? row : list + "," + row;
					if (!Flash::Set(keys.holder, keys.convention->list[2], Value(joined.c_str()))) {
						return;
					}
					TraceLog::Line("menu", "{:s}: list columns take {:s}", name, row);
				}
				Report(*a_params.movie, GiveOwn(*a_params.movie, keys, row), row);
			}
		};

		// Called by the stage before each of vanilla's Pip-Boy change events
		// reaches the page. The movie ties the shared object to the Pip-Boy's
		// page, so each time the INV page loads anew its lists get a new one
		// with no own columns. This gives the new one the column before the
		// page builds its list. The other movies never send the event.
		class Changed final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				if (!a_params.movie) {
					return;
				}
				// Before the settings load, Loaded gives the first column.
				auto keys = Find(*a_params.movie);
				if (keys.shape != Shape::kFound || !Flash::Bool(keys.settings, keys.convention->own.ready)) {
					return;
				}
				const auto row = HeldRow();
				if (!Names(Flash::String(keys.holder, keys.convention->list[2]), row)) {
					return;
				}
				Report(*a_params.movie, GiveOwn(*a_params.movie, keys, row), row);
			}
		};

		// Each lives as long as the plugin, see Flash.h.
		Loaded  g_loaded;
		Changed g_changed;

		// Hears the event after which the movie's shared object may be a new
		// one, ahead of the page. Passes over a movie with no own columns.
		void Listen(Scaleform::GFx::Movie& a_movie, const Keys& a_keys)
		{
			const auto& own = a_keys.convention->own;
			if (!ClassOf(a_movie, own.core)) {
				return;
			}
			Value listener;
			a_movie.CreateFunction(&listener, &g_changed);

			// The page hears the event at the default priority 0 and the
			// movie's own listener at -1, so 1 runs before both.
			const std::array<Value, 4> args{ Value(own.remade), listener, Value(false), Value(std::int32_t{ 1 }) };
			Value                      stage;
			if (!a_movie.GetVariable(&stage, "_root.stage") || !stage.IsObject() || !stage.Invoke("addEventListener", args)) {
				Noted(a_movie, "stage to hear a new page on"sv, "a page loaded anew may leave CND to the 3 columns its lists pick"sv);
			}
		}
	}

	// Reads as "PipboyMenu.swf: list columns found by the movie's own column
	// keys", then "PipboyMenu.swf: list columns take $ItemInfo_CND" once the
	// movie's settings have loaded, and "PipboyMenu.swf: list columns give
	// $ItemInfo_CND a column of its own, beside the 3 they pick" where the
	// movie has own columns.
	bool GiveColumn(Scaleform::GFx::Movie& a_movie, std::string_view a_row, bool a_give)
	{
		auto keys = Find(a_movie);
		if (keys.shape == Shape::kNone) {
			return false;
		}
		if (keys.shape == Shape::kOther) {
			Noted(a_movie, "list column keys"sv, "its lists get no CND column"sv);
			return false;
		}
		Found(a_movie, "list columns"sv, "by the movie's own column keys"sv);
		if (!a_give) {
			return true;
		}

		Hold(a_row);
		Value fn;
		a_movie.CreateFunction(&fn, &g_loaded);
		if (!Flash::Call(keys.settings, keys.convention->loaded, std::span{ &fn, std::size_t{ 1 } })) {
			Noted(a_movie, "way to add a list column"sv, "its lists get no CND column"sv);
			return false;
		}
		Listen(a_movie, keys);
		return true;
	}
}
