#pragma once

#include "hxef/Plugin.h"

// The inventory the container and barter screens list beside the player's,
// asked of the open screen, so food spoiling and the fridges read it in 1
// place, and the open barter screen itself.
namespace OtherSide
{
	// The open barter screen, kept alive while the answer is held, or none
	// while it is closed.
	[[nodiscard]] Scaleform::Ptr<RE::BarterMenu> Barter();

	// The container the container screen lists, or none while it is closed.
	[[nodiscard]] RE::NiPointer<RE::TESObjectREFR> Container();

	// The chest the barter screen lists the trader's goods from, or none
	// while it is closed.
	[[nodiscard]] RE::NiPointer<RE::TESObjectREFR> TraderChest();
}
