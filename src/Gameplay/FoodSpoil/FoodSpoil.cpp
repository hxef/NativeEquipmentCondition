#include "Gameplay/FoodSpoil/FoodSpoil.h"

#include "Core/Settings/Settings.h"
#include "Gameplay/FoodSpoil/Food.h"
#include "Gameplay/FoodSpoil/Kinds.h"
#include "Gameplay/FoodSpoil/Stamp.h"

#include "hxef/Events.h"

#include <array>
#include <cstdint>
#include <utility>
#include <vector>

namespace FoodSpoil
{
	namespace
	{
		// The player and every loaded companion, held while their food is
		// stamped.
		std::vector<RE::NiPointer<RE::Actor>> Carriers()
		{
			std::vector<RE::NiPointer<RE::Actor>> carriers;
			if (auto* player = RE::PlayerCharacter::GetSingleton()) {
				carriers.emplace_back(player);
			}
			auto* lists = RE::ProcessLists::GetSingleton();
			if (!lists) {
				return carriers;
			}
			const std::array handles{ &lists->highActorHandles, &lists->middleHighActorHandles, &lists->middleLowActorHandles,
				&lists->lowActorHandles };
			for (const auto* list : handles) {
				for (const auto& handle : *list) {
					if (auto actor = handle.get(); actor && actor->IsPlayerTeammate() && !actor->IsDead(true)) {
						carriers.push_back(std::move(actor));
					}
				}
			}
			return carriers;
		}

		void StampAndSay(bool a_afterLoad)
		{
			const auto today = Today();
			if (!Settings::NecOn() || !Settings::bFoodSpoils.GetValue() || !today) {
				return;
			}
			// Turned on in play, NEC.food.log is written again with the
			// settings of the moment. Turned on at the main menu, it is
			// written at the first load.
			if (!a_afterLoad || !FoodLogWritten()) {
				WriteFoodLog();
			}
			std::uint32_t stamped = 0;
			for (const auto& carrier : Carriers()) {
				stamped += StampHeld(*carrier, *today, false);
			}
			if (a_afterLoad) {
				REX::INFO("After the load, {:d} stacks of food you and your companions carry start to spoil.", stamped);
			} else {
				REX::INFO("Food spoiling is on. {:d} stacks of food you and your companions carry start to spoil.", stamped);
			}
		}
	}

	void Install()
	{
		InstallEat(Part::kFoodBite);
		InstallHunger(Part::kFoodHunger);
		InstallCook(Part::kFoodCook);
		InstallFertilizer(Part::kFertilizer);
		InstallTakeOrder(Part::kFoodTakeOrder);
	}

	void Load()
	{
		ForgetFoodLog();
		LoadKinds();
		LoadRads();
		LoadFridges();
		WatchBodies();
		WatchMenus();
		if (!Settings::NecOn() || !Settings::bFoodSpoils.GetValue()) {
			REX::INFO("Food spoiling is off.");
		} else if (WriteFoodLog()) {
			REX::INFO("Food spoiling is on, see NEC.food.log.");
		} else {
			REX::INFO("Food spoiling is on.");
		}
	}

	void Unload()
	{
		ForgetPlay();
		UnloadFridges();
		UnloadRads();
		UnloadSickness();
		UnloadKinds();
		ForgetFoodLog();
	}

	void ForgetPlay()
	{
		ForgetEaten();
		ForgetMeals();
		ForgetStackTrace();
	}

	void StampCarried()
	{
		StampAndSay(false);
	}

	void StampCarriedAfterLoad()
	{
		// A full reset is deleting every form, so it is no time to walk an
		// inventory.
		const auto* main = RE::Main::GetSingleton();
		if (main && main->resetGame) {
			return;
		}
		// A task, so the companions are read on the engine's thread. The line
		// healths follow whatever the switches say, since the ini may have
		// changed since the save.
		hxef::Events::Later([] {
			StampAndSay(true);
			SyncCarried();
		});
	}

	void SyncCarried()
	{
		const auto today = Today();
		auto*      player = RE::PlayerCharacter::GetSingleton();
		if (!today) {
			return;
		}
		for (const auto& carrier : Carriers()) {
			const auto foods = SyncLines(*carrier, *today);
			if (carrier.get() != player) {
				continue;
			}
			for (auto* food : foods) {
				Relist(*player, *food);
			}
		}
	}

	bool Spoils(const RE::TESBoundObject& a_object)
	{
		return Settings::bFoodSpoils.GetValue() && KindOf(a_object) != Kind::kNever;
	}

	bool SpoiledStack(const RE::TESBoundObject& a_object, RE::ExtraDataList* a_extra)
	{
		const auto freshness = FreshnessOf(a_object, a_extra);
		return freshness && *freshness <= 0.0F;
	}
}
