#include "UI/Mcm/Bridge.h"

#include "Condition/CraftingPerks/CraftingPerks.h"
#include "Condition/Provenance/Provenance.h"
#include "Core/ItemCards.h"
#include "Core/Settings/Settings.h"
#include "Gameplay/ArmorRating.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/SpawnCondition/SpawnCondition.h"

#include "hxef/Events.h"

#include <array>
#include <atomic>
#include <utility>

// What the game keeps worked out from a setting, done again a frame after the
// MCM page changes it, or a pick, a reset or a delete of a preset. OWES lists
// which setting asks for which. Hxef Core tells NEC of a change from the page
// through NEC's answer in Answers.cpp.
namespace Mcm
{
	namespace
	{
		// -------------------------------------------------------------------
		// What the game keeps worked out from a setting
		// -------------------------------------------------------------------

		// Which follow up a change of a setting asks for.
		struct Owes
		{
			const Settings::Named* setting;
			FollowUp               followUp;
		};

		constexpr Owes OWES[]{
			// bNecOn changes every card, resistance and perk line NEC adds,
			// and a fusion core's price.
			{ &Settings::bNecOn, FollowUp::kCards },
			{ &Settings::bNecOn, FollowUp::kAmmoCards },
			{ &Settings::bNecOn, FollowUp::kResistances },
			{ &Settings::bNecOn, FollowUp::kPerks },
			{ &Settings::bNecOn, FollowUp::kFoodCards },
			{ &Settings::bPlainApparelNeverWears, FollowUp::kCards },
			{ &Settings::fDamageFloor, FollowUp::kCards },
			{ &Settings::fWeaponPenaltyStart, FollowUp::kCards },
			{ &Settings::fArmorFloor, FollowUp::kCards },
			{ &Settings::fArmorFloor, FollowUp::kResistances },
			{ &Settings::fArmorPenaltyStart, FollowUp::kCards },
			{ &Settings::fArmorPenaltyStart, FollowUp::kResistances },
			{ &Settings::fValueExponent, FollowUp::kCards },
			{ &Settings::fValueExponent, FollowUp::kAmmoCards },
			// A fusion core's card is an Ammo card, a power armor piece's an
			// Apparel card.
			{ &Settings::bFusionCorePricesFollowCharge, FollowUp::kAmmoCards },
			{ &Settings::bPowerArmorPricesFollowCondition, FollowUp::kCards },
			{ &Settings::fFireRateFloor, FollowUp::kCards },
			{ &Settings::fAccuracyFloor, FollowUp::kCards },
			{ &Settings::fRangeFloor, FollowUp::kCards },
			{ &Settings::fAutoWearRateMult, FollowUp::kCards },
			{ &Settings::fSuppressedWearRateMult, FollowUp::kCards },
			{ &Settings::bPowerArmorCardCnd, FollowUp::kCards },
			// The Pip-Boy keeps its cards, so the marks beside CND go or come
			// with the rate only once they are built again.
			{ &Settings::bCardWearRate, FollowUp::kCards },
			// Item card CND adds or drops the CND row of every card, food's
			// freshness row among them.
			{ &Settings::iItemCardCnd, FollowUp::kCards },
			{ &Settings::iItemCardCnd, FollowUp::kFoodCards },
			// iCndDecimals changes every CND row.
			{ &Settings::iCndDecimals, FollowUp::kCards },
			{ &Settings::iCndDecimals, FollowUp::kFoodCards },
			// bCndColumn changes the number a CND row is given at "CND
			// decimals" Off, see Condition::CardValue.
			{ &Settings::bCndColumn, FollowUp::kCards },
			{ &Settings::bCndColumn, FollowUp::kFoodCards },
			// These change a line NEC adds to a perk description. bLockSpares
			// changes none.
			{ &Settings::bWorkbenchRepair, FollowUp::kPerks },
			{ &Settings::bSpareRepair, FollowUp::kPerks },
			{ &Settings::iPerkComponentDiscount, FollowUp::kPerks },
			{ &Settings::iRepairLock, FollowUp::kPerks },
			{ &Settings::iPerkLock, FollowUp::kPerks },
			{ &Settings::fBenchCostMult, FollowUp::kPerks },
			{ &Settings::fSuppliesOnlyFrom, FollowUp::kPerks },
			{ &Settings::iRepairSupplies, FollowUp::kPerks },
			{ &Settings::fFreeMendFrom, FollowUp::kPerks },
			// These change the order of carried food or the CND its line
			// health stands for, or put it on or take it off.
			{ &Settings::iFoodStacks, FollowUp::kFoodLines },
			{ &Settings::bFoodSpoils, FollowUp::kFoodLines },
			{ &Settings::bNecOn, FollowUp::kFoodLines },
		};

		std::atomic<bool>                                                   g_queued{ false };
		std::array<std::atomic<bool>, std::to_underlying(FollowUp::kTotal)> g_owes{};

		bool Take(FollowUp a_followUp)
		{
			return g_owes[std::to_underlying(a_followUp)].exchange(false);
		}

		// Run by F4SE a frame later, with no inventory lock held, see
		// ItemCards.h. Queue frees the queued flag as this starts, so a change
		// made while this runs queues it again and is never lost.
		void RunFollowUps()
		{
			if (Take(FollowUp::kCards)) {
				ItemCards::Refresh(RE::ENUM_FORM_ID::kWEAP);
				ItemCards::Refresh(RE::ENUM_FORM_ID::kARMO);
			}
			if (Take(FollowUp::kFoodCards)) {
				ItemCards::Refresh(RE::ENUM_FORM_ID::kALCH);
			}
			if (Take(FollowUp::kAmmoCards)) {
				ItemCards::Refresh(RE::ENUM_FORM_ID::kAMMO);
			}
			if (Take(FollowUp::kResistances)) {
				if (auto* player = RE::PlayerCharacter::GetSingleton()) {
					ArmorRating::Refresh(*player);
				}
				// The game adds an NPC's resistances up again only on a change
				// of clothes, so every loaded NPC is asked as well.
				if (auto* lists = RE::ProcessLists::GetSingleton()) {
					const std::array handles{ &lists->highActorHandles, &lists->middleHighActorHandles,
						&lists->middleLowActorHandles, &lists->lowActorHandles };
					for (const auto* list : handles) {
						for (const auto& handle : *list) {
							if (const auto actor = handle.get()) {
								ArmorRating::Refresh(*actor);
							}
						}
					}
				}
			}
			if (Take(FollowUp::kCarried) && SpawnCondition::CanKeepCarried()) {
				SpawnCondition::KeepCarried();
			}
			if (Take(FollowUp::kFood) && SpawnCondition::CanKeepCarried()) {
				FoodSpoil::StampCarried();
			}
			// After the stamps above, so newly stamped food is ordered too.
			if (Take(FollowUp::kFoodLines) && SpawnCondition::CanKeepCarried()) {
				FoodSpoil::SyncCarried();
			}
			if (Take(FollowUp::kPerks)) {
				CraftingPerks::RetellPipboy();
			}
		}
	}

	void Queue(FollowUp a_followUp)
	{
		g_owes[std::to_underlying(a_followUp)].store(true);
		hxef::Events::LaterOnce(g_queued, RunFollowUps);
	}

	void Followed(const Settings::Named& a_setting)
	{
		for (const auto& [setting, followUp] : OWES) {
			if (setting == &a_setting) {
				Queue(followUp);
			}
		}
		// What arrived while Worn loot was off has no condition, so it goes
		// to full now and not only at the next load.
		if (&a_setting == &Settings::bSpawnCondition && Settings::bSpawnCondition.GetValue()) {
			Queue(FollowUp::kCarried);
		}
		// Food carried while food spoiling was off starts fresh now.
		if (&a_setting == &Settings::bFoodSpoils && Settings::bFoodSpoils.GetValue()) {
			Queue(FollowUp::kFood);
		}
		// bNecOn back on does what Worn loot and food spoiling each do as they
		// turn on. No preset holds bNecOn, so only its switch gets here.
		if (&a_setting == &Settings::bNecOn && Settings::bNecOn.GetValue()) {
			if (Settings::bSpawnCondition.GetValue()) {
				Queue(FollowUp::kCarried);
			}
			if (Settings::bFoodSpoils.GetValue()) {
				Queue(FollowUp::kFood);
			}
		}
		// Built or dropped at once, so the next roll finds the areas the
		// slider says. Only a move to or from off changes them.
		if (&a_setting == &Settings::fLootAreaEffect) {
			Provenance::FollowAreaEffect();
		}
	}
}
