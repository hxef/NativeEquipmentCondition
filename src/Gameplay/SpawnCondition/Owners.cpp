#include "Gameplay/SpawnCondition/Owners.h"

#include <initializer_list>

namespace SpawnCondition
{
	const RE::BGSOutfit* PlayersOutfit(const RE::ExtraDataList& a_extra)
	{
		const auto* player = RE::PlayerCharacter::GetSingleton();
		const auto* npc = player ? player->GetNPC() : nullptr;
		const auto* stamp = a_extra.GetByType<RE::ExtraOutfitItem>();
		if (!npc || !stamp) {
			return nullptr;
		}
		for (const auto* outfit : { npc->defOutfit, npc->sleepOutfit }) {
			if (outfit && outfit->formID == stamp->outfit) {
				return outfit;
			}
		}
		return nullptr;
	}

	bool Showpiece(const RE::BGSInventoryList* a_list, RE::ExtraDataList& a_extra)
	{
		if (!a_list) {
			return false;
		}
		const auto owner = a_list->owner.get();
		return owner && !owner->IsActor() && a_extra.GetLegendaryMod() != nullptr;
	}
}
