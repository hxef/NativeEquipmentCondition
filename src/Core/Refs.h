#pragma once

#include "hxef/Forms.h"
#include "hxef/Plugin.h"

// What a reference says of itself that more than 1 of NEC's files asks.
namespace Refs
{
	// The container a_ref sits in, as its own extra data names it, or null
	// for a reference lying in the world.
	[[nodiscard]] inline RE::NiPointer<RE::TESObjectREFR> ContainerOf(const RE::TESObjectREFR& a_ref)
	{
		const auto* handles = hxef::Forms::Extra<RE::ExtraReferenceHandles>(a_ref);
		return handles ? handles->containerRef.get() : nullptr;
	}
}
