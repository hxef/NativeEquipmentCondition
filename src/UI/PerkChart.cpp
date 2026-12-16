#include "UI/PerkChart.h"

#include "Condition/CraftingPerks/CraftingPerks.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "UI/Flash.h"
#include "UI/MenuMovies.h"
#include "UI/Roles/PerkCard.h"

#include <array>
#include <string>

namespace PerkChart
{
	namespace
	{
		using Scaleform::GFx::Value;

		// Called by the chart every frame. The chart sets the card's text from
		// its own script on every move of the mouse and every rank key, and a
		// field that sizes itself grows at each of those sets, so the field is
		// set up once and only checked after that. A field another mod already
		// sizes is left as it is.
		class FrameListener final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				// While bNecOn is off the field stays vanilla's.
				if (!Settings::NecOn()) {
					return;
				}
				auto field = a_params.movie ? Roles::PerkCard::Description(*a_params.movie) : std::nullopt;
				if (!field || Flash::String(*field, "autoSize"sv) != "none"sv) {
					return;
				}

				// Centre keeps the field's top and its width, and only its
				// height follows the lines, since the field wraps its words.
				if (Flash::Set(*field, "autoSize"sv, Value("center"))) {
					TraceLog::Line("menu", "LevelUpMenu.swf: the perk card's description sizes itself to its text, so every line shows");
				}
			}
		};

		// NEC's own members on a list row: its words before NEC's line, and
		// the words NEC gave it. While the row still reads what NEC gave it,
		// the line goes back on the kept words, so a line that changed or went
		// off since replaces the old one and never stands beside it. Kept on
		// the row, so they go with the menu's list and nothing needs clearing.
		constexpr const char* BARE = "necBareDescription";
		constexpr const char* GIVEN = "necGivenDescription";

		// Gives 1 list row the line the chart's hook gives the same rank, or
		// takes NEC's line back off it.
		void Tell(Scaleform::GFx::Movie& a_movie, Roles::PerkCard::ListRow& a_row)
		{
			const auto* rank = a_row.rank;
			if (!rank) {
				return;
			}
			const auto line = CraftingPerks::LineFor(*rank);
			const auto given = Flash::Member(a_row.row, GIVEN);
			if (line.empty() && !given.IsString()) {
				return;
			}

			// Words that differ from what NEC gave are new, from a fresh row
			// or from the menu itself, and NEC's line goes after them.
			const auto  kept = Flash::Member(a_row.row, BARE);
			const auto* gave = given.IsString() ? given.GetString() : nullptr;
			const auto* had = kept.IsString() ? kept.GetString() : nullptr;
			const auto  bare = gave && had && a_row.words == gave ? std::string{ had } : a_row.words;

			// Joined with a space, as the hook joins it. Words that hold the
			// line already, from a menu that reads them through the hook, get
			// no 2nd.
			auto words = bare;
			if (!line.empty() && bare.find(line) == std::string::npos) {
				words += words.empty() ? "" : " ";
				words += line;
			}
			if (words == a_row.words) {
				return;
			}

			// NEC's members go first. A row that takes none keeps its words,
			// so it never gets a line NEC could not take back.
			if (!Flash::Set(a_row.row, BARE, Value(bare.c_str())) || !Flash::Set(a_row.row, GIVEN, Value(words.c_str())) ||
				!Roles::PerkCard::SetWords(a_row, words)) {
				return;
			}

			// The menu asks at every move, so the trace says each rank once.
			if (TraceLog::IsOpen()) {
				const auto shown = MenuMovies::FileOf(a_movie);
				const auto file = shown.empty() ? "a menu movie"sv : shown;
				const auto name = RE::TESFullName::GetFullName(*rank);
				if (line.empty()) {
					TraceLog::Once("menu", "{:s}: list row {:s} [{:08X}] reads its own words again", file, name, rank->formID);
				} else {
					TraceLog::Once("menu", "{:s}: list row {:s} [{:08X}] gets NEC's line \"{:s}\"", file, name, rank->formID, line);
				}
			}
		}

		// Called by the stage each time a list's pick moves, before the menu
		// prints the pick. Every row is told, not only the picked one, so a
		// row the menu prints without an event of its own reads the same.
		// Vanilla's chart sends no such event, and a list whose rows lack
		// the members gives no rows.
		class ListListener final : public Scaleform::GFx::FunctionHandler
		{
		public:
			void Call(const Params& a_params) override
			{
				if (!a_params.movie || a_params.argCount < 1) {
					return;
				}
				for (auto& row : Roles::PerkCard::ListRows(*a_params.movie, a_params.args[0])) {
					Tell(*a_params.movie, row);
				}
			}
		};

		// Each lives as long as the plugin, see Flash.h.
		FrameListener g_frameListener;
		ListListener  g_listListener;
	}

	void OnMovieLoaded(Scaleform::GFx::Movie& a_movie, std::string_view a_file)
	{
		if (!MenuMovies::IsMovie(a_file, "LevelUpMenu.swf"sv)) {
			return;
		}

		Value stage;
		if (!a_movie.GetVariable(&stage, "_root.stage") || !stage.IsObject()) {
			REX::WARN("The level up menu has no stage to listen on, so its perk card keeps its description field's own size and a perk list there gets no NEC line.");
			return;
		}

		Value listener;
		a_movie.CreateFunction(&listener, &g_frameListener);
		if (!stage.Invoke("addEventListener", std::array{ Value("enterFrame"), listener })) {
			REX::WARN("The level up menu refused the frame listener, so its perk card keeps its description field's own size.");
		}

		Value lists;
		a_movie.CreateFunction(&lists, &g_listListener);
		if (!Roles::PerkCard::HearLists(stage, lists)) {
			REX::WARN("The level up menu refused the list listener, so a perk list there gets no NEC line.");
		}
	}
}
