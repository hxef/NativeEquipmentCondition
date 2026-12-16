#include "Condition/CraftingPerks/Perks.h"

#include "Condition/CraftingPerks/Ladder.h"
#include "Condition/CraftingPerks/Recipes.h"

#include "hxef/Vanilla.h"

#include <algorithm>
#include <cstdint>
#include <span>

namespace CraftingPerks
{
	namespace
	{
		// Scrapper01 in Fallout4.esm, by its ID, the same on OG and AE. Its
		// next ranks are walked from it.
		constexpr RE::TESFormID SCRAPPER = 0x065E65;

		// Gives every rank of each perk in a_first its line, in a_perks.
		void TellRanks(Perks& a_perks, std::span<const RE::BGSPerk* const> a_first)
		{
			// Walked from the first rank, and each next rank asks a higher
			// level, so the count is the rank. The line names what the perk's
			// mods go on, weapons, armor or both, since Science unlocks laser
			// receivers and lead lined armor alike. The repair lock's condition
			// counts from the highest rank the recipes ask, 4 of Gun Nut in
			// vanilla.
			for (const auto* first : a_first) {
				const auto    ranks = Ranks(first);
				const auto    gates = GatesOf(a_perks, first);
				const auto    highest = std::min(AsksOf(a_perks, first), ranks);
				const auto*   walk = first;
				std::uint32_t at = 0;
				do {
					at++;
					a_perks.told.push_back({ static_cast<const RE::TESDescription*>(walk), ranks, walk, at, gates.weapons > 0, gates.armor > 0, highest });
					walk = walk->nextPerk;
				} while (walk && walk != first && at < LADDER_LIMIT);
			}
		}

		// Gives every rank of Scrapper the spare repair line, in a_perks. Its
		// ranks set the shares of the uncommon and rare components scrapping
		// gives, which is what a spare is worth, see Materials::Yield.
		void TellScrapper(Perks& a_perks)
		{
			const auto* first = hxef::FormIn<RE::BGSPerk>(SCRAPPER, hxef::Vanilla::MASTER);
			const auto* walk = first;
			while (walk && a_perks.scrapper.size() < LADDER_LIMIT) {
				a_perks.scrapper.push_back(walk);
				walk = walk->nextPerk == first ? nullptr : walk->nextPerk;
			}
		}
	}

	void Note(std::vector<Tally>& a_tally, const RE::BGSPerk* a_perk, std::uint32_t a_count)
	{
		const auto found = std::find_if(a_tally.begin(), a_tally.end(),
			[a_perk](const Tally& a_seen) { return a_seen.perk == a_perk; });
		if (found != a_tally.end()) {
			found->count += a_count;
		} else {
			a_tally.push_back({ a_perk, a_count });
		}
	}

	Gates GatesOf(const Perks& a_perks, const RE::BGSPerk* a_perk)
	{
		const auto found = a_perk ? a_perks.gates.find(a_perk) : a_perks.gates.end();
		return found != a_perks.gates.end() ? found->second : Gates{};
	}

	std::uint32_t AsksOf(const Perks& a_perks, const RE::BGSPerk* a_perk)
	{
		const auto found = a_perk ? a_perks.asks.find(a_perk) : a_perks.asks.end();
		return found != a_perks.asks.end() ? found->second : 0U;
	}

	std::uint32_t Weight(const Perks& a_perks, const RE::BGSPerk* a_perk)
	{
		const auto gates = GatesOf(a_perks, a_perk);
		return gates.weapons + gates.armor;
	}

	std::shared_ptr<Perks> Measure(Counted& a_counted)
	{
		auto perks = std::make_shared<Perks>();
		for (const auto* perk : hxef::g_dataHandler->GetFormArray<RE::BGSPerk>()) {
			if (perk) {
				perks->all.insert(perk);
			}
		}

		// Which slots the weapons and armor that take part offer, so a recipe
		// can be matched to the kinds its mod could go on.
		const auto slots = SlotsOffered();
		a_counted.weaponCount = slots.weaponCount;
		a_counted.armorCount = slots.armorCount;

		// Every recipe that needs a perk counts that perk once for every kind
		// of weapon the mod it builds could go on, or once for armor.
		std::array<std::vector<Tally>, KINDS> byKind;
		std::vector<Tally>                    byArmor;
		std::vector<const RE::BGSPerk*>       ladders;
		std::vector<const RE::BGSPerk*>       alone;

		for (const auto* recipe : hxef::g_dataHandler->GetFormArray<RE::BGSConstructibleObject>()) {
			const auto* built = recipe ? recipe->createdItem : nullptr;
			if (!built) {
				continue;
			}

			LaddersOf(*recipe, perks->all, ladders);
			if (ladders.empty()) {
				continue;
			}

			// Every recipe counts, before the reach test, settlement objects
			// too: an item's bill reads scrap recipes beside mod recipes, see
			// Of and Materials.h, and a scrap recipe builds a form list.
			for (const auto* ladder : ladders) {
				auto& most = perks->asks[ladder];
				most = std::max(most, RankAsked(*recipe, ladder));
			}

			const auto reach = ReachOf(*built, slots);
			if (reach.kinds == 0 && !reach.armor) {
				continue;
			}

			a_counted.gated += reach.kinds != 0 ? 1 : 0;
			a_counted.armorGated += reach.armor ? 1 : 0;
			for (const auto* ladder : ladders) {
				auto& gates = perks->gates[ladder];
				gates.weapons += reach.kinds != 0 ? 1 : 0;
				gates.armor += reach.armor ? 1 : 0;
				for (std::size_t kind = 0; kind < KINDS; kind++) {
					if (reach.kinds & (1U << kind)) {
						Note(byKind[kind], ladder, 1);
					}
				}
				if (reach.armor) {
					Note(byArmor, ladder, 1);
				}
			}

			// A perk that is the only one a part needs can price a gun on its
			// own. The 4 combat perks never are in vanilla: every Handmade
			// Rifle receiver that needs Commando names Gun Nut beside it.
			if (ladders.size() == 1 &&
				std::find(alone.begin(), alone.end(), ladders.front()) == alone.end()) {
				alone.push_back(ladders.front());
			}
		}

		// What each kind falls back on: the perk that unlocks most of the mods
		// it can take. Ties go to the perk that unlocks more of the load order,
		// never to the player's ranks, so the result is the same for everyone.
		const auto winner = [&perks](const std::vector<Tally>& a_said) {
			const RE::BGSPerk* best = nullptr;
			std::uint32_t      most = 0;
			for (const auto& said : a_said) {
				if (said.count > most ||
					(said.count == most && Weight(*perks, said.perk) > Weight(*perks, best))) {
					best = said.perk;
					most = said.count;
				}
			}
			return best;
		};
		for (std::size_t kind = 0; kind < KINDS; kind++) {
			perks->kinds[kind] = winner(byKind[kind]);
		}
		perks->armor = winner(byArmor);

		// The perks that can price a repair, for the description hook. A perk
		// that can never price one gets no line, which keeps Demolition Expert
		// unchanged.
		auto&      saying = a_counted.saying;
		const auto remember = [&saying](const RE::BGSPerk* a_perk) {
			if (a_perk && std::find(saying.begin(), saying.end(), a_perk) == saying.end()) {
				saying.push_back(a_perk);
			}
		};
		for (const auto* perk : alone) {
			remember(perk);
		}
		for (const auto* perk : perks->kinds) {
			remember(perk);
		}
		remember(perks->armor);

		// Every rank of those perks, the only ones that price a repair, see
		// LaddersOf. Filled here and not with the perk page lines, so a change
		// to the lines never changes a price.
		for (const auto* first : saying) {
			const auto*   walk = first;
			std::uint32_t at = 0;
			do {
				at++;
				perks->pricing.insert(walk);
				walk = walk->nextPerk;
			} while (walk && walk != first && at < LADDER_LIMIT);
		}
		TellRanks(*perks, saying);
		TellScrapper(*perks);
		return perks;
	}
}
