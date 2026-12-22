#include "UI/Hud/PickupBar/Look.h"

#include "Condition/Condition.h"
#include "Core/Settings/Settings.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"
#include "Gameplay/SpawnCondition/SpawnCondition.h"

#include "hxef/Events.h"
#include "hxef/Patch/Patch.h"

#include <array>
#include <cstdint>
#include <mutex>
#include <optional>
#include <utility>

namespace PickupBar
{
	namespace
	{
		using hxef::Patch::AE;
		using hxef::Patch::CallSite;
		using hxef::Patch::OG;

		// -------------------------------------------------------------------
		// Where the game builds the prompt
		// -------------------------------------------------------------------

		// The HUD model's update calls HUDRolloverModel::Update whenever the
		// crosshair's pick or what the prompt reads changed, right after the
		// quick container's update. Not where the state is sent: that happens
		// only when the text changes, so 2 items of the same name side by side
		// would share 1 prompt.
		constexpr CallSite LOOK_SITES[] = {
			{ AE{ 2222046, 0x370 }, OG{ 90433, 0x380 }, "pickup prompt state" },
		};

		std::array<hxef::Patch::Link<void(RE::HUDRolloverModel*)>, 1> g_lookLink;

		// -------------------------------------------------------------------
		// What the prompt's item reads
		// -------------------------------------------------------------------

		// The condition as Condition::CardWhole and in tenths, whether the
		// item still waits for its first roll, and its kind, empty for a food.
		struct Reading
		{
			std::int32_t                   percent{ 0 };
			std::uint32_t                  tenths{ 0 };
			bool                           unrolled{ false };
			std::optional<Condition::Kind> kind;
		};

		// The condition of a weapon or a piece of armor that wears, or the
		// freshness of a food that spoils now, or nothing for anything else.
		// A piece with no condition yet reads full, as its pickup would give
		// it with Worn loot off. With Worn loot on, an item that waits for its
		// taker reads nothing until the shop lists it or a take rolls it, see
		// SpawnCondition::WaitsForTaker.
		std::optional<Reading> Read(RE::TESObjectREFR& a_ref)
		{
			auto* base = a_ref.GetObjectReference();
			auto* extra = a_ref.extraList.get();
			if (!base) {
				return std::nullopt;
			}
			std::optional<Reading> reading;
			if (base->IsWeapon() || base->Is(RE::ENUM_FORM_ID::kARMO)) {
				if (const auto tenths = Condition::Tenths(*base, extra)) {
					const auto kind = base->IsWeapon() ? Condition::Kind::kWeapon : Condition::Kind::kArmor;
					reading = Reading{ static_cast<std::int32_t>(Condition::CardWhole(*tenths)), *tenths, extra && Condition::IsUnrolled(extra->GetHealthPerc()), kind };
				}
			} else if (const auto fresh = FoodSpoil::FreshnessOf(*base, extra)) {
				const auto tenths = Condition::CardTenths(*fresh, false);
				reading = Reading{ static_cast<std::int32_t>(Condition::CardWhole(tenths)), tenths, extra && FoodSpoil::Unrolled(*extra), std::nullopt };
			}
			if (reading && reading->unrolled && Settings::bSpawnCondition.GetValue() && SpawnCondition::WaitsForTaker(a_ref)) {
				return std::nullopt;
			}
			return reading;
		}

		// -------------------------------------------------------------------
		// The kept item
		// -------------------------------------------------------------------

		// The game writes it and the HUD reads it, each on its own thread.
		std::mutex            g_keptLock;
		std::optional<Looked> g_kept;

		void Keep(std::optional<Looked> a_looked)
		{
			if (a_looked) {
				Trace::Line("cnd", "Pickup prompt shows {:s} at {:s}%", a_looked->name, Condition::TenthText(a_looked->tenths));
			}
			const std::scoped_lock l{ g_keptLock };
			g_kept = std::move(a_looked);
		}

		// Rolls a_item on F4SE's task queue, which runs it outside the HUD
		// model's update and every lock. The prompt sends nothing new for the
		// roll, as its text stays the same, so the kept item takes the rolled
		// percent from here while the prompt still shows it.
		void QueueRoll(RE::ObjectRefHandle a_item)
		{
			hxef::Events::Later([a_item]() {
				const auto ref = a_item.get();
				if (!ref || !SpawnCondition::RollOnLook(*ref)) {
					return;
				}
				const auto reading = Read(*ref);
				if (!reading) {
					return;
				}
				const std::scoped_lock l{ g_keptLock };
				if (g_kept && g_kept->item == a_item) {
					g_kept->percent = reading->percent;
					g_kept->tenths = reading->tenths;
					Trace::Line("cnd", "Pickup prompt's {:s} rolled on the first look, now {:s}%", g_kept->name, Condition::TenthText(reading->tenths));
				}
			});
		}

		// Stands in for HUDRolloverModel::Update. The crosshair's pick is the
		// item "E) Take" picks up, which is what the prompt was just built for.
		void LookHk(RE::HUDRolloverModel* a_model)
		{
			g_lookLink[0](a_model);

			if (!g_lookLink[0].Live() || Settings::iPickupCnd.Form() == Settings::Cnd::kOff) {
				Keep(std::nullopt);
				return;
			}
			auto*      pick = RE::CrosshairPickData::GetSingleton();
			const auto item = pick ? pick->GetTargetHandle() : RE::ObjectRefHandle{};
			const auto ref = item.get();
			const auto reading = ref ? Read(*ref) : std::nullopt;
			const auto* name = reading ? ref->GetDisplayFullName() : nullptr;
			if (!name || !*name) {
				Keep(std::nullopt);
				return;
			}
			Keep(Looked{ name, reading->percent, reading->tenths, item, reading->kind });
			if (reading->unrolled) {
				QueueRoll(item);
			}
		}
	}

	// -------------------------------------------------------------------
	// Patching the prompt and reading its item
	// -------------------------------------------------------------------

	bool PatchLook()
	{
		const auto hooks = hxef::Patch::PerSite<std::size(LOOK_SITES)>([]<std::size_t I>() { return &LookHk; });
		return hxef::Patch::PatchAll(LOOK_SITES, RE::ID::HUDRolloverModel::Update, hooks, g_lookLink,
			       "The pickup prompt notes the condition of the item it shows") > 0;
	}

	std::optional<Looked> Kept()
	{
		const std::scoped_lock l{ g_keptLock };
		return g_kept;
	}
}
