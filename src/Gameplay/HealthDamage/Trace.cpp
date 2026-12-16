#include "Gameplay/HealthDamage/Trace.h"

#include "Core/TraceLog/TraceLog.h"
#include "hxef/Hash.h"

#include <bit>

namespace HealthDamage
{
	bool Repeats(std::atomic<std::uint64_t>& a_last, std::initializer_list<float> a_values, std::uint64_t a_scope)
	{
		// FNV-1a with each number mixed in whole.
		auto hash = hxef::Hash::Mix(a_scope);
		for (const auto value : a_values) {
			hash = hxef::Hash::Mix(std::bit_cast<std::uint32_t>(value), hash);
		}

		return a_last.exchange(hash, std::memory_order_relaxed) == hash;
	}

	std::uint64_t NpcScope(const RE::TESForm& a_who)
	{
		return (std::uint64_t{ Trace::Npc::Blocks() } << 32) | a_who.formID;
	}
}
