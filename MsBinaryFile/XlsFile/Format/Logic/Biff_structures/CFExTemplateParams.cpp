/*
 * Copyright (C) Ascensio System SIA, 2009-2026
 *
 * This program is a free software product. You can redistribute it and/or
 * modify it under the terms of the GNU Affero General Public License (AGPL)
 * version 3 as published by the Free Software Foundation, together with the
 * additional terms provided in the LICENSE file.
 *
 * This program is distributed WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. For
 * details, see the GNU AGPL at: https://www.gnu.org/licenses/agpl-3.0.html
 *
 * You can contact Ascensio System SIA by email at info@onlyoffice.com
 * or by postal mail at 20A-6 Ernesta Birznieka-Upisha Street, Riga,
 * LV-1050, Latvia, European Union.
 *
 * The interactive user interfaces in modified versions of the Program
 * are required to display Appropriate Legal Notices in accordance with
 * Section 5 of the GNU AGPL version 3.
 *
 * No trademark rights are granted under this License.
 *
 * All non-code elements of the Product, including illustrations,
 * icon sets, and technical writing content, are licensed under the
 * Creative Commons Attribution-ShareAlike 4.0 International License:
 * https://creativecommons.org/licenses/by-sa/4.0/legalcode
 *
 * This license applies only to such non-code elements and does not
 * modify or replace the licensing terms applicable to the Program's
 * source code, which remains licensed under the GNU Affero General
 * Public License v3.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */

/*
 * SPDX-FileCopyrightText: Euro-Office contributors
 * Modified by Euro-Office contributors, see MODIFICATIONS.txt
 */

#include "CFExTemplateParams.h"

namespace XLS
{

CFExTemplateParams::CFExTemplateParams(): data{}
{

}

BiffStructurePtr CFExTemplateParams::clone()
{
	return BiffStructurePtr(new CFExTemplateParams(*this));
}


void CFExTemplateParams::load(CFRecord& record)
{
	record.loadAnyData(data);
}

void CFExTemplateParams::save(CFRecord& record)
{
    record.storeAnyData(data);
}

// The text that the formula of such a rule looks for: SEARCH("text",A1) or LEFT(A1,LEN("text"))="text"
static std::wstring searchedText(const std::wstring & formula)
{
	size_t start = formula.find(L"SEARCH(");
	start = start != std::wstring::npos ? start + 7 : formula.find(L"LEN(");
	if (start == std::wstring::npos) return L"";
	if (formula.compare(start, 4, L"LEN(") == 0) start += 4;

	if (start < formula.size() && formula[start] == L'"')
	{
		std::wstring text;
		for (size_t i = start + 1; i < formula.size(); ++i)
		{
			if (formula[i] == L'"')
			{
				if (i + 1 >= formula.size() || formula[i + 1] != L'"') break;
				++i;
			}
			text += formula[i];
		}
		return text;
	}
	const size_t end = formula.find_first_of(L",)", start);
	return end == std::wstring::npos ? L"" : formula.substr(start, end - start);
}

bool CFExTemplateParams::getRule(_UINT16 icfTemplate, const std::wstring & formula, Rule & rule) const
{
	auto add = [&rule](const wchar_t* name, const std::wstring & value) { rule.attributes.push_back(std::make_pair(std::wstring(name), value)); };

	switch (icfTemplate)
	{
		case 0x05:
			rule.type = L"top10";
			rule.withFormula = false;
			if (!data.filter.fTop)		add(L"bottom", L"1");
			if (data.filter.fPercent)	add(L"percent", L"1");
			add(L"rank", std::to_wstring(data.filter.iParam));
			return true;
		case 0x07:
		case 0x1B:
			rule.type = icfTemplate == 0x07 ? L"uniqueValues" : L"duplicateValues";
			rule.withFormula = false;
			return true;
		case 0x08:
		{
			static const wchar_t* types[]		= { L"containsText", L"notContainsText", L"beginsWith", L"endsWith" };
			static const wchar_t* operators[]	= { L"containsText", L"notContains", L"beginsWith", L"endsWith" };

			const std::wstring text = searchedText(formula);
			if (data.text.ctp > 3 || text.empty()) return false;

			rule.type = types[data.text.ctp];
			add(L"operator", operators[data.text.ctp]);
			add(L"text", text);
			return true;
		}
		case 0x09: rule.type = L"containsBlanks";		return true;
		case 0x0A: rule.type = L"notContainsBlanks";	return true;
		case 0x0B: rule.type = L"containsErrors";		return true;
		case 0x0C: rule.type = L"notContainsErrors";	return true;
		case 0x19:
		case 0x1A:
		case 0x1D:
		case 0x1E:
			rule.type = L"aboveAverage";
			rule.withFormula = false;
			if (icfTemplate == 0x1A || icfTemplate == 0x1E)	add(L"aboveAverage", L"0");
			if (icfTemplate == 0x1D || icfTemplate == 0x1E)	add(L"equalAverage", L"1");
			if (data.averages.iParam > 0)					add(L"stdDev", std::to_wstring(data.averages.iParam));
			return true;
		default:
			break;
	}
	if (icfTemplate >= 0x0F && icfTemplate <= 0x18)
	{
		static const wchar_t* periods[] = { L"today", L"tomorrow", L"yesterday", L"last7Days", L"lastMonth", L"nextMonth",
			L"thisWeek", L"nextWeek", L"lastWeek", L"thisMonth" };
		rule.type = L"timePeriod";
		add(L"timePeriod", periods[icfTemplate - 0x0F]);
		return true;
	}
	return false;
}

} // namespace XLS

