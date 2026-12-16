#include "UI/Hud/QuickContainer/Rows.h"

#include "Condition/Condition.h"
#include "Core/TraceLog/TraceLog.h"
#include "Gameplay/FoodSpoil/FoodSpoil.h"

#include "hxef/Patch/Patch.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <format>
#include <mutex>
#include <string_view>

namespace QuickContainer
{
	namespace
	{
		using hxef::Patch::AE;
		using hxef::Patch::CallSite;
		using hxef::Patch::OG;

		// -------------------------------------------------------------------
		// Where the game builds the rows
		// -------------------------------------------------------------------

		// HUDQuickContainerDataModel::AddItemRows builds the rows, one
		// InventoryItemDisplayData each, once the model knows the container and
		// before it sends them to the HUD.
		constexpr CallSite ROWS_SITES[] = {
			{ AE{ 2221633, 0xA64 }, OG{ 352670, 0x772 }, "quick container rows" },
		};

		// The one place AddItemRows makes a row for an inventory entry. The row
		// of dots and the row for a locked container come from elsewhere.
		constexpr CallSite ROW_SITES[] = {
			{ AE{ RE::ID::HUDQuickContainerDataModel::AddItemRows.ae(), 0x26F }, OG{ RE::ID::HUDQuickContainerDataModel::AddItemRows.og(), 0x1B7 }, "quick container row" },
		};

		// The row AddItemRows adds last when more entries follow, see
		// HUDQuickContainerDataModel.h. RowHk never sees it.
		constexpr std::string_view DOTS_ROW{ "..." };

		// -------------------------------------------------------------------
		// The rows of one build
		// -------------------------------------------------------------------

		// One row as the game built it and the condition of the stack behind
		// it. The better mark is kept for the trace alone.
		struct Row
		{
			RE::BSFixedStringCS name;
			std::uint32_t       count{ 0 };
			Reading             reading;
			bool                better{ false };
		};

		// The rows of one build, in the order the widget shows them.
		struct Rows
		{
			std::array<Row, MAX_ROWS> rows;
			std::size_t               size{ 0 };
		};

		bool Same(const Rows& a_lhs, const Rows& a_rhs)
		{
			if (a_lhs.size != a_rhs.size) {
				return false;
			}
			for (std::size_t i = 0; i < a_lhs.size; i++) {
				const auto& lhs = a_lhs.rows[i];
				const auto& rhs = a_rhs.rows[i];
				if (!(lhs.name == rhs.name) || lhs.count != rhs.count || lhs.reading != rhs.reading) {
					return false;
				}
			}
			return true;
		}

		// How many builds are kept for the HUD to match against. The HUD shows
		// a build a frame later and every move of the selection makes a new
		// one.
		constexpr std::size_t KEPT_BUILDS = 4;

		// The kept builds, newest first. The game writes and the HUD reads,
		// each on its own thread.
		std::mutex                    g_buildsLock;
		std::array<Rows, KEPT_BUILDS> g_builds;

		// The rows as the trace last wrote them, kept apart since the better
		// mark changes only the trace.
		std::mutex  g_tracedLock;
		std::string g_traced;

		// One line whenever the rows change, as the widget shows them.
		void TraceRows(const Rows& a_rows)
		{
			if (!Trace::IsOpen()) {
				return;
			}

			std::string text;
			for (std::size_t i = 0; i < a_rows.size; i++) {
				const auto& row = a_rows.rows[i];
				text += i == 0 ? "" : ", ";
				text += row.name.c_str();
				if (row.count > 1) {
					text += std::format(" ({:d})", row.count);
				}
				if (row.reading.percent >= 0) {
					text += std::format(" {:d}%", row.reading.percent);
				}
				if (row.better) {
					text += " better";
				}
			}

			{
				const std::scoped_lock l{ g_tracedLock };
				if (text == g_traced) {
					return;
				}
				g_traced = text;
			}
			Trace::Line("cnd", "quick container rows {:s}", text.empty() ? "none"sv : std::string_view{ text });
		}

		void Publish(const Rows& a_rows)
		{
			const std::scoped_lock l{ g_buildsLock };
			if (Same(g_builds.front(), a_rows)) {
				return;
			}
			std::shift_right(g_builds.begin(), g_builds.end(), 1);
			g_builds.front() = a_rows;
		}

		// -------------------------------------------------------------------
		// Noting each row's condition as the game builds it
		// -------------------------------------------------------------------

		// The condition of the item an entry stands for, or NO_CONDITION. The
		// entry names its item by inventory handle and its stacks by index, and
		// the first stack is where the row's name comes from. Food that spoils
		// reads its freshness in a_holder instead, as the pickup bar does.
		Reading ConditionOf(const RE::InventoryUserUIInterfaceEntry& a_entry, const RE::TESObjectREFR* a_holder)
		{
			const auto* inventory = RE::BGSInventoryInterface::GetSingleton();
			const auto* item = inventory && !a_entry.stackIndex.empty() ? inventory->RequestInventoryItem(a_entry.invHandle.id) : nullptr;
			const auto* stack = item ? item->GetStackByID(a_entry.stackIndex[0]) : nullptr;
			if (!stack) {
				return Reading{};
			}
			const auto percent = Condition::Percent(*item, stack);
			const auto tenths = Condition::Tenths(*item, stack);
			if (percent && tenths) {
				return Reading{ static_cast<std::int32_t>(*percent), *tenths };
			}
			const auto fresh = item->object ? FoodSpoil::FreshnessOf(*item->object, stack->extra.get(), a_holder) : std::nullopt;
			return fresh ? Reading{ static_cast<std::int32_t>(std::lround(*fresh * 100.0F)), Condition::CardTenths(*fresh, false) } : Reading{};
		}

		// The conditions of the rows AddItemRows is making. The 2 hooks run one
		// inside the other on one thread, and this is how the inner hands the
		// outer what it found.
		struct Building
		{
			std::array<Reading, MAX_ROWS> readings{};
			std::size_t                   made{ 0 };
		};

		thread_local Building* t_building = nullptr;

		// What ShowsFridge says. The main thread writes it and the HUD's
		// reads it.
		std::atomic<bool> g_fridge{ false };

		std::array<hxef::Patch::Link<RE::InventoryItemDisplayData*(RE::InventoryItemDisplayData*, const RE::ObjectRefHandle&, const RE::InventoryUserUIInterfaceEntry&)>, 1> g_rowLink;
		std::array<hxef::Patch::Link<void(RE::HUDQuickContainerDataModel*, RE::QuickContainerStateData&)>, 1> g_rowsLink;

		// Stands in for InventoryItemDisplayData's constructor in AddItemRows.
		// The owner's handle arrives by address. It is the container the rows
		// stand for, a body, a box, a fridge or a companion.
		RE::InventoryItemDisplayData* RowHk(RE::InventoryItemDisplayData* a_this, const RE::ObjectRefHandle& a_inventoryRef,
			const RE::InventoryUserUIInterfaceEntry& a_entry)
		{
			const auto result = g_rowLink[0](a_this, a_inventoryRef, a_entry);

			if (auto* building = t_building; building && building->made < MAX_ROWS && g_rowLink[0].Live()) {
				building->readings[building->made++] = ConditionOf(a_entry, a_inventoryRef.get().get());
			}
			return result;
		}

		// Stands in for AddItemRows. a_state is the state it fills.
		void RowsHk(RE::HUDQuickContainerDataModel* a_model, RE::QuickContainerStateData& a_state)
		{
			if (!g_rowsLink[0].Live()) {
				g_rowsLink[0](a_model, a_state);
				return;
			}
			Building building;
			t_building = &building;
			g_rowsLink[0](a_model, a_state);
			t_building = nullptr;

			// The game sets the container before it builds the rows, and its
			// name only after.
			g_fridge.store(FoodSpoil::IsFridgeRef(a_state.containerRef.get().get()), std::memory_order_relaxed);

			// AddItemRows makes its item rows first, each through RowHk, then
			// the row of dots when more entries follow. Rows are matched to
			// conditions by order, so a skipped row would shift every later
			// meter. A build whose item rows do not line up with the
			// conditions noted shows no meters, which is safe.
			Rows        rows;
			const auto& items = a_state.itemData;
			rows.size = std::min<std::size_t>(items.size(), MAX_ROWS);
			const bool dots = rows.size == building.made + 1 && items[rows.size - 1].itemName == DOTS_ROW;
			const bool aligned = building.made == rows.size || dots;
			for (std::size_t i = 0; i < rows.size; i++) {
				auto& row = rows.rows[i];
				row.name = items[i].itemName;
				row.count = items[i].itemCount;
				row.reading = aligned && i < building.made ? building.readings[i] : Reading{};
				row.better = items[i].isBetterThanEquippedItem;
			}
			Publish(rows);
			TraceRows(rows);
		}

		// -------------------------------------------------------------------
		// Reading a name on screen
		// -------------------------------------------------------------------

		// The characters a sorting tag opens and closes with.
		constexpr std::string_view TAG_OPENS{ "[({|" };
		constexpr std::string_view TAG_CLOSES{ "])}|" };

		// Whether a row's text is the name the game built. A UI mod may put a
		// sorting tag and a space before the name once the rows reach the
		// widget and draw the tag as an icon, so "Shotgun Shell" reads
		// "[AmmoShells] Shotgun Shell".
		bool SameName(std::string_view a_shown, std::string_view a_name)
		{
			if (a_shown == a_name) {
				return true;
			}
			if (a_shown.size() < a_name.size() + 3 || !a_shown.ends_with(a_name)) {
				return false;
			}
			const auto tag = a_shown.substr(0, a_shown.size() - a_name.size() - 1);
			return a_shown[tag.size()] == ' ' && TAG_OPENS.contains(tag.front()) && TAG_CLOSES.contains(tag.back());
		}
	}

	// -------------------------------------------------------------------
	// Matching the rows on screen to a build
	// -------------------------------------------------------------------

	std::optional<std::array<Reading, MAX_ROWS>> FindConditions(const std::array<Shown, MAX_ROWS>& a_shown, std::size_t a_size)
	{
		const std::scoped_lock l{ g_buildsLock };
		for (const auto& build : g_builds) {
			if (build.size != a_size) {
				continue;
			}

			auto same = true;
			for (std::size_t i = 0; i < a_size && same; i++) {
				same = build.rows[i].count == a_shown[i].count && SameName(a_shown[i].text, build.rows[i].name.c_str());
			}
			if (!same) {
				continue;
			}

			std::array<Reading, MAX_ROWS> readings{};
			for (std::size_t i = 0; i < build.size; i++) {
				readings[i] = build.rows[i].reading;
			}
			return readings;
		}
		return std::nullopt;
	}

	bool ShowsFridge()
	{
		return g_fridge.load(std::memory_order_relaxed);
	}

	bool PatchRows()
	{
		const auto rowHooks = hxef::Patch::PerSite<std::size(ROW_SITES)>([]<std::size_t I>() { return &RowHk; });
		const auto row = hxef::Patch::PatchAll(ROW_SITES, RE::ID::InventoryItemDisplayData::ctor, rowHooks, g_rowLink,
			"Quick container rows note their CND");

		const auto rowsHooks = hxef::Patch::PerSite<std::size(ROWS_SITES)>([]<std::size_t I>() { return &RowsHk; });
		const auto rows = hxef::Patch::PatchAll(ROWS_SITES, RE::ID::HUDQuickContainerDataModel::AddItemRows, rowsHooks, g_rowsLink,
			"Quick container rows hand their CND to the HUD");

		return row > 0 && rows > 0;
	}
}
