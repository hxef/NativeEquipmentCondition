#pragma once

#include "hxef/Plugin.h"

#include <cstdint>
#include <optional>
#include <string>

// Condition is the vanilla health extra data on an inventory stack,
// MIN_HEALTH to MAX_HEALTH. Each kind of item has its own folder saying which
// items of that kind take part and how fast one wears, WeaponWear.h for weapons
// and ArmorWear.h for armor. Equipped.h reads what an actor holds and has on.
// What a worn weapon does to damage, price and jamming, and what a worn piece
// of armor does to protection, lives in Gameplay.
namespace Condition
{
	// Just under 1. SetHealthPerc at exactly 1.0 removes the extra data, and
	// above 1.0 the item is worth more, leftover Skyrim code.
	inline constexpr float MAX_HEALTH = 0.9999999F;

	// Broken is exactly 0, the value the game itself calls broken: IsItemBroken
	// returns true at 0 or less, and CanEquip then says "You must repair this
	// item before equipping it." It says so for an item being taken off too,
	// which BrokenEquip.h lets through. The unmodified game only writes a
	// health on power armor pieces and fusion cores, and only shows that
	// message at the power armor station, so for weapons and armor the rule is
	// there but never used. The engine's search for the equipped item also
	// returns 0 when it finds nothing, and EquippedHealthHk in
	// HealthDamage/Combat.cpp turns that into full condition.
	inline constexpr float MIN_HEALTH = 0.0F;

	// What a stack with no health extra data reads as. Such an item counts as
	// new.
	inline constexpr float INVALID_HEALTH = -1.0F;

	// A world item made after the install that no holder has rolled yet.
	// Reads as full. It is the float just under 1.0, one step above
	// MAX_HEALTH, so only an exact compare tells it apart from an item at full.
	inline constexpr float UNROLLED = 0x1.fffffep-1F;
	static_assert(MAX_HEALTH < UNROLLED && UNROLLED < 1.0F);

	[[nodiscard]] constexpr bool IsUnrolled(float a_health)
	{
		return a_health == UNROLLED;
	}

	// Whether a write from a_before to a_after broke the item: it reached 0
	// from a health above, from none or from the mark of an unrolled item.
	[[nodiscard]] constexpr bool Breaks(float a_before, float a_after)
	{
		return a_after == MIN_HEALTH && a_before != MIN_HEALTH;
	}

	// The health an extra data list carries, or INVALID_HEALTH for a list
	// carrying none and for no list at all, which count as new.
	float HealthOf(RE::ExtraDataList* a_extra);

	// The same for a stack, by its extra data list.
	float HealthOf(const RE::BGSInventoryItem::Stack* a_stack);

	// The instance data a_extra carries, or a_base, the record's own, when it
	// carries none. The engine only builds instance data for an item with a mod
	// list, and can leave the extra data entry with an empty pointer, so the
	// fallback checks the pointer and not the entry. a_extra can be null.
	template <class Data>
	[[nodiscard]] const Data& InstanceDataOf(const RE::ExtraDataList* a_extra, const Data& a_base)
	{
		const auto* extra = a_extra ? a_extra->GetByType<RE::ExtraInstanceData>() : nullptr;
		return extra && extra->data ? static_cast<const Data&>(*extra->data) : a_base;
	}

	// Whether this object takes part at all. Weapons and armor, and
	// WeaponWear.h and ArmorWear.h say which of each. A patch's list can take
	// some out, see Excluded.h, and so can Settings::bPlainApparelNeverWears.
	// Damage is not a test: a laser has 0 physical damage and keeps it all in
	// damage types.
	bool WearsOut(const RE::TESBoundObject& a_object);

	// The same question as a reason: nullptr for an object that takes part,
	// otherwise a short phrase for the trace log saying what ruled it out.
	// WearsOut is written in terms of this, so the 2 cannot disagree.
	const char* WhyNoCondition(const RE::TESBoundObject& a_object);

	// WearsOut and WhyNoCondition by the kind's own rule, the list and the
	// switch aside, for a measure over the whole load order, so neither
	// changes more than its own items.
	bool        KindWearsOut(const RE::TESBoundObject& a_object);
	const char* KindWhyNoCondition(const RE::TESBoundObject& a_object);

	// The 2 kinds of item that wear, for a sentence or a refresh that has to
	// name one. Only meaningful for an object WearsOut says yes to.
	enum class Kind
	{
		kWeapon,
		kArmor,
	};

	// Which kind a_object is: armor for an ARMO record, a weapon otherwise.
	Kind KindOf(const RE::TESBoundObject& a_object);

	// The whole percent a scrap yield counts from, rounded half up, or nothing
	// for an item that does not wear. No menu shows it, see CardText. a_stack
	// can be null. An item with no health extra data counts as new, which the
	// engine's reader reports as -1. Only an item at full gives 100 and only a
	// broken one gives 0.
	std::optional<double> Percent(const RE::BGSInventoryItem& a_item, const RE::BGSInventoryItem::Stack* a_stack);

	// The same for a_object with a_extra as its health's list, an item lying
	// in the world for one. a_extra can be null.
	std::optional<double> Percent(const RE::TESBoundObject& a_object, RE::ExtraDataList* a_extra);

	// Full condition in tenths of a percent, the unit condition is counted
	// in.
	inline constexpr std::uint32_t FULL_TENTHS = 1000;

	// 10 tenths make 1 percent.
	inline constexpr std::uint32_t TENTHS_PER_PERCENT = 10;

	// The most a worn item reads in tenths, 99.9, so only an item at full
	// reads 100.
	inline constexpr std::uint32_t MOST_WORN_TENTHS = FULL_TENTHS - 1;

	// The settings of iCndDecimals, by their number. They change only how
	// condition is written, so nothing but CardText, BoxText, CardValue and
	// ItemCard::PrintsTenth asks for them.
	enum class CardDecimals : std::int32_t
	{
		// Whole numbers, cut down, and a tenth in the repair boxes.
		kOff = 0,
		// A tenth only when it is not 0: 97.5 and 98.
		kFractions = 1,
		// Always a tenth: 97.5 and 98.0.
		kAlways = 2
	};

	// iCndDecimals as it stands. Any other number reads as Always.
	[[nodiscard]] CardDecimals Decimals();

	// The condition at a_health in tenths, 0 to 1000, the number every
	// repair, price, lock and setting counts from, the same at every
	// iCndDecimals. a_wears is true for gear and false for food, which has no
	// top cap. a_health is rounded half up to the tenth, 1 at least for any
	// health above 0, 999 at most for worn gear, and 1000 for a health below
	// 0, no health extra data.
	[[nodiscard]] std::uint32_t CardTenths(float a_health, bool a_wears);

	// a_tenths cut down to a whole percent, and 1 for 1 to 9 tenths, so only
	// a broken item or spoiled food gives 0: 94.9% is 94 and 99.9% is 99. The
	// number a card shows at Off, and what every CND bar fills to. Cut and
	// never rounded up, so a gun shown at 95 has reached 95.
	[[nodiscard]] std::uint32_t CardWhole(std::uint32_t a_tenths);

	// CardTenths of an item that wears, as Percent reads it, or nothing for
	// one that does not. a_stack can be null.
	std::optional<std::uint32_t> Tenths(const RE::BGSInventoryItem& a_item, const RE::BGSInventoryItem::Stack* a_stack);

	// The same for a_object with a_extra as its health's list. a_extra can be
	// null.
	std::optional<std::uint32_t> Tenths(const RE::TESBoundObject& a_object, RE::ExtraDataList* a_extra);

	// a_tenths as the card writes it, with no %. A full item is "100" in
	// every setting. At Off CardWhole, "98" and "97", at Fractions "98" and
	// "97.5", at Always "98.0" and "97.5". The mark is a point in every
	// language, as vanilla's own cards write a weight.
	[[nodiscard]] std::string CardText(std::uint32_t a_tenths);

	// a_tenths as every repair box writes it: at Off always with its tenth,
	// "98.0" and "97.5", since a repair counts them, else as CardText.
	[[nodiscard]] std::string BoxText(std::uint32_t a_tenths);

	// A point a setting starts from, in tenths, such as "97.5". A whole point
	// is written whole, "25" and never "25.0", in every setting.
	[[nodiscard]] std::string PointText(std::uint32_t a_tenths);

	// a_tenths always with its tenth, "98.0", "97.5" and "100.0", in every
	// setting. The trace log writes a condition this way, so it shows the
	// number a repair, lock or price counted from. It writes a whole percent
	// only for what is whole in itself: a repair level, a bar's fill and
	// penalty mark, and a scrapped item, whose yield counts from Percent.
	// A line that quotes a card, a box or the HUD keeps the text as drawn.
	[[nodiscard]] std::string TenthText(std::uint32_t a_tenths);

	// The value a card is given for a_tenths. Vanilla and UI mods cut a
	// number's text after its precision without rounding, and a float tenth
	// can sit just under its value: a Weight of 4.2 prints as 4.1. So a tenth
	// goes a hair above, 97.5 as 97.505, the way WearRateChange feeds a rate
	// change. A full item and at Fractions a whole value go exact.
	//
	// At Off it is CardWhole, and while bCndColumn is on a smaller hair, 97.6%
	// as 97.003 and 97.9% as 97.0036. A UI replacer's CND column prints both
	// as 97 and still sorts them by the tenth. A list without that column can
	// print the hair as 97.00, and a row that gets precision 1 as 97.0, so
	// both take CardWhole alone.
	[[nodiscard]] double CardValue(std::uint32_t a_tenths);

	// Where wear starts to cost an item of a_kind, fWeaponPenaltyStart or
	// fArmorPenaltyStart, kept between 0 and 1. A value that is not a number
	// counts as 1.
	float Start(Kind a_kind);

	// Start as a whole percent, from 1 to 99, or 0 where no CND bar marks it,
	// at 0 and 1. The CND bars and the MCM page ask it. It compares with
	// CardWhole, so a bar at 74.6% stops short of a mark at 75.
	[[nodiscard]] std::int32_t StartPercent(Kind a_kind);

	// The share of a full stat an item of a_kind keeps at a_health. At its
	// start and above it keeps all of it, and below it the share runs in a
	// straight line down to a_floor at 0. A health below 0, meaning none was
	// ever written, and one at MAX_HEALTH or above both count as new. At a
	// floor of 0.66 and a start of 1 a gun at 0.5 keeps 0.83, and at a start
	// of 0.5 a gun at 0.25 keeps the same.
	float Share(float a_health, float a_floor, Kind a_kind);

	// The health to write for a whole percent. 100 becomes MAX_HEALTH, just
	// under 1, since the engine deletes a health set to exactly 1, and an item
	// with no health counts as never touched.
	float FromPercent(std::uint32_t a_percent);

	// The same for a condition in tenths, 704 for 70.4%, so the card reads
	// a_tenths back. At a_percent times 10 it is FromPercent to the bit.
	float FromTenths(std::uint32_t a_tenths);

	// Whether Decrease would change a_health, what HealthOf reads off a stack,
	// by taking a_amount off, see Changes in Condition.cpp. The game lists the
	// player's item in the Pip-Boy again after every write, even one that
	// changes nothing, so a wear asks this before it picks a stack and picks
	// none for a no. The trace line then says so, naming a_object and a_source
	// as Decrease does. Always a no, with no line, while bNecOn is off, so
	// nothing wears. Runs under the inventory lock.
	bool Lowers(float a_health, const RE::TESBoundObject& a_object, float a_amount, const char* a_source, bool a_theirs);

	// Takes a_amount off the health in a_extra, kept between MIN_HEALTH and
	// MAX_HEALTH. a_object and a_source name the item and the event on the
	// trace line, gun fire or a melee hit, and a_scale is how many ordinary
	// uses the event counted as, already included in a_amount. a_theirs sends
	// the line to the NPC log, for an item someone else is wearing down.
	// Nothing is written when nothing comes off, so an item never touched stays
	// untouched. Returns true when the health changed. Runs under the
	// inventory lock, so the caller acts on a change after releasing it.
	bool Decrease(RE::ExtraDataList& a_extra, const RE::TESBoundObject& a_object, float a_amount, const char* a_source, float a_scale,
		bool a_theirs = false);
}
