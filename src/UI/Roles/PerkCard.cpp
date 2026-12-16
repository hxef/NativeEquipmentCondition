#include "UI/Roles/PerkCard.h"

#include "UI/Roles/Conventions.h"

#include "hxef/Flash.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <limits>

namespace Roles::PerkCard
{
	namespace
	{
		// Vanilla's place, read off LevelUpMenu.swf, the same on OG and AE.
		constexpr const char* DESCRIPTION_PATH = "_root.Menu_mc.PerkInfo_mc.DescriptionText_tf";

		// A form ID as a movie keeps it, in any of the 3 number types. A
		// signed int holds an ID from 80000000 up below 0, so each is read
		// back to its 32 bits. Nothing for 0 or a number no form ID can be.
		[[nodiscard]] std::optional<RE::TESFormID> FormOf(const Value& a_value)
		{
			std::optional<RE::TESFormID> form;
			switch (a_value.GetType()) {
			case Value::ValueType::kInt:
				form = static_cast<RE::TESFormID>(a_value.GetInt());
				break;
			case Value::ValueType::kUInt:
				form = a_value.GetUInt();
				break;
			case Value::ValueType::kNumber:
				{
					// Through 64 bits, since a number past the signed range
					// would not fit 32.
					const auto number = a_value.GetNumber();
					if (std::isfinite(number) && number == std::trunc(number) &&
						number >= std::numeric_limits<std::int32_t>::min() && number <= std::numeric_limits<std::uint32_t>::max()) {
						form = static_cast<RE::TESFormID>(static_cast<std::int64_t>(number));
					}
					break;
				}
			default:
				break;
			}
			return form && *form != 0 ? form : std::nullopt;
		}
	}

	std::optional<Value> Description(Scaleform::GFx::Movie& a_movie)
	{
		Value field;
		if (!a_movie.GetVariable(&field, DESCRIPTION_PATH) || !field.IsDisplayObject() ||
			!hxef::Flash::Member(field, "text"sv).IsString() || !hxef::Flash::Member(field, "autoSize"sv).IsString()) {
			Noted(a_movie, "perk card description"sv, "the menu's own field decides how a long perk description shows"sv);
			return std::nullopt;
		}
		Found(a_movie, "perk card description"sv, "at vanilla's place"sv);
		return field;
	}

	bool HearLists(Value& a_stage, const Value& a_heard)
	{
		auto heard = a_stage.IsObject();
		for (const auto& list : Conventions::PERK_LISTS) {
			const std::array args{ Value(list.moved), a_heard, Value(true) };
			heard = heard && a_stage.Invoke("addEventListener", args);
		}
		return heard;
	}

	std::vector<ListRow> ListRows(Scaleform::GFx::Movie& a_movie, const Value& a_event)
	{
		std::vector<ListRow> rows;
		const auto           type = hxef::Flash::String(a_event, "type"sv);
		const auto           list = hxef::Flash::Member(a_event, "target"sv);
		for (const auto& convention : Conventions::PERK_LISTS) {
			if (type != convention.moved) {
				continue;
			}
			const auto entries = hxef::Flash::Member(list, convention.rows);
			const auto size = entries.IsArray() ? entries.GetArraySize() : 0;
			for (std::uint32_t i = 0; i < size; i++) {
				Value row;
				if (!entries.GetElement(i, &row) || !row.IsObject()) {
					continue;
				}
				// Only a perk rank, since a list of skills names actor
				// values, which carry words of their own too.
				const auto  form = FormOf(hxef::Flash::Member(row, convention.form));
				const auto* named = form ? RE::TESForm::GetFormByID(*form) : nullptr;
				const auto* rank = named ? named->As<RE::BGSPerk>() : nullptr;
				const auto  words = hxef::Flash::Member(row, convention.description);
				const auto* text = words.IsString() ? words.GetString() : nullptr;
				if (rank && text) {
					rows.push_back(ListRow{ row, rank, text, convention.description });
				}
			}
			if (!rows.empty()) {
				Found(a_movie, "perk list rows"sv, "by the movie's own row keys"sv);
				return rows;
			}
		}
		return rows;
	}

	bool SetWords(ListRow& a_row, const std::string& a_words)
	{
		if (!a_row.key || !hxef::Flash::Set(a_row.row, a_row.key, Value(a_words.c_str()))) {
			return false;
		}
		a_row.words = a_words;
		return true;
	}
}
