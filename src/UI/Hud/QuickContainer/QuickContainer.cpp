#include "UI/Hud/QuickContainer/QuickContainer.h"

#include "Core/Settings/Settings.h"
#include "UI/Hud/HudParts/HudParts.h"
#include "UI/Hud/QuickContainer/FridgeIcon.h"
#include "UI/Hud/QuickContainer/Meters.h"
#include "UI/Hud/QuickContainer/Rows.h"

#include "hxef/Movies.h"

namespace QuickContainer
{
	namespace
	{
		// -------------------------------------------------------------------
		// What the feature keeps
		// -------------------------------------------------------------------

		// Whether both calls were patched. The meters need both: one notes each
		// row's condition and the other receives the finished rows.
		bool g_patched = false;

		HudParts::Waiter g_waiter{ &Settings::iQuickContainerCnd, [](Scaleform::GFx::Movie& a_movie) { AddMeters(a_movie); } };

		// The fridge icon is made only once food spoils, since it loads a file
		// the game ships.
		HudParts::Waiter g_iconWaiter{ &Settings::bFoodSpoils, [](Scaleform::GFx::Movie& a_movie) { AddFridgeIcon(a_movie); } };
	}

	// -------------------------------------------------------------------
	// Each HUD movie, and patching the rows
	// -------------------------------------------------------------------

	void OnMovieLoaded(Scaleform::GFx::Movie& a_movie, std::string_view a_file)
	{
		if (g_patched && hxef::Movies::IsMovie(a_file, "HUDMenu.swf"sv)) {
			ForgetMeters();
			ForgetFridgeIcon();
			g_waiter.Watch(a_movie, "the quick container's CND");
			g_iconWaiter.Watch(a_movie, "the fridge icon");
		}
	}

	void Install()
	{
		g_patched = PatchRows();
	}
}
