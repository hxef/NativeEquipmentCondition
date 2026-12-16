#pragma once

#include "hxef/Plugin.h"

#include <span>

// The inventory the container and barter screens list beside the player's,
// asked of the open screen, so food spoiling, the fridges and the trader
// repair read it in 1 place, the open barter screen itself, and building
// the lists of either screen again.
namespace OtherSide
{
	// The open barter screen, kept alive while the answer is held, or none
	// while it is closed.
	[[nodiscard]] Scaleform::Ptr<RE::BarterMenu> Barter();

	// The container the container screen lists, or none while it is closed.
	[[nodiscard]] RE::NiPointer<RE::TESObjectREFR> Container();

	// Where a trade at a_menu pays and a sale lands: the chest the screen
	// lists the trader's goods from, or the trader where there is none, as
	// vanilla trades pay. None for no screen.
	[[nodiscard]] RE::NiPointer<RE::TESObjectREFR> Purse(RE::BarterMenu* a_menu);

	// The Purse of the open barter screen, or none while it is closed.
	[[nodiscard]] RE::NiPointer<RE::TESObjectREFR> TraderPurse();

	// Builds the trader's side of a_menu again, from the trader and every
	// chest behind them, as vanilla does after a trade. That also releases
	// the copy it had. The screen never lists the chest itself.
	void Recopy(RE::BarterMenu& a_menu);

	// Has the open container or barter screen build its lines again: the
	// player's side for a_mine, through the screen's own list of what
	// changed, and the other side whole when a_theirs. The trader's side is
	// built again only while no trade is pending, since a new copy drops what
	// was picked. Then both lists are drawn again, once. Nothing while neither
	// screen is open or nothing changed.
	void Relist(std::span<RE::TESBoundObject* const> a_mine, bool a_theirs);
}
