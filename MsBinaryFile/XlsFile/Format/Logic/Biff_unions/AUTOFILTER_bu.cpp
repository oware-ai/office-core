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

#include "AUTOFILTER.h"
#include "SORTDATA12.h"

#include "../Biff_records/AutoFilterInfo.h"
#include "../Biff_records/AutoFilter12.h"
#include "../Biff_records/AutoFilter.h"
#include "../Biff_records/ContinueFrt12.h"
#include "../Biff_structures/AF12Criteria.h"
#include "../Biff_structures/AF12CellIcon.h"
#include "../Biff_structures/CFMultistate.h"
#include "../Biff_structures/DXFN12List.h"
#include "../Biff_structures/CellRangeRef.h"

#include <algorithm>

namespace XLS
{

AUTOFILTER::AUTOFILTER()
{
}

AUTOFILTER::~AUTOFILTER()
{
}

class Parenthesis_AUTOFILTER_1: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_AUTOFILTER_1)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_AUTOFILTER_1(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if (!proc.optional<AutoFilter>())
		{
			if(!proc.mandatory<AutoFilter12>())
			{
				return false;
			}
		}
		return true;
	};
};


BaseObjectPtr AUTOFILTER::clone()
{
	return BaseObjectPtr(new AUTOFILTER(*this));
}

// AUTOFILTER = AutoFilterInfo *(AutoFilter / (AutoFilter12 *ContinueFrt12)) *SORTDATA12
const bool AUTOFILTER::loadContent(BinProcessor& proc)
{
	if(!proc.mandatory<AutoFilterInfo>()) 
	{
		return false;
	}
	
	global_info_ = proc.getGlobalWorkbookInfo();

	m_AutoFilterInfo = elements_.back();
	elements_.pop_back();

	int count = proc.repeated<Parenthesis_AUTOFILTER_1>(0, 0);
	while(count > 0)
	{
		if (elements_.back()->get_type() == typeAutoFilter)
		{
			m_arFilters.insert(m_arFilters.begin(), elements_.back());
		}
		else
		{
			AutoFilter12* af12 = dynamic_cast<AutoFilter12*>(elements_.back().get());
			if (af12)
			{
				int ind = af12->iEntry;
				std::map<int, std::vector<BaseObjectPtr>>::iterator it = m_mapFilters12.find(ind);
				if (it != m_mapFilters12.end())
				{
					it->second.push_back(elements_.back());
				}
				else
				{
					std::vector<BaseObjectPtr> ar;
					ar.push_back(elements_.back());

					m_mapFilters12.insert(std::make_pair(ind, ar));
				}
			}
		}
		elements_.pop_back();
		count--;
	}	
	
	count = proc.repeated<SORTDATA12>(0, 0);
	while(count > 0)
	{
		m_arSORTDATA12.insert(m_arSORTDATA12.begin(), elements_.back());
		elements_.pop_back();
		count--;
	}
	return true;
}

const bool AUTOFILTER::saveContent(BinProcessor& proc)
{
    if(m_AutoFilterInfo == nullptr)
        return  false;
    proc.mandatory(*m_AutoFilterInfo);
    for(auto i : m_arFilters)
        if(i!= nullptr)
		{
            proc.mandatory(*i);
			if(i->get_type() == typeAutoFilter12)
			{
				auto castedPtr = static_cast<AutoFilter12*>(i.get());
				if(castedPtr->cCriteria > 0 && castedPtr->ft == 0)
				{
					for(auto j : castedPtr->arAF12Criteries)
					{
						CFRecord binDataRec(rt_ContinueFrt12, proc.getGlobalWorkbookInfo());
						j->save(binDataRec);
						ContinueFrt12 tempRecord;
						tempRecord.frtHeader.grbitFrt.fFrtRef = castedPtr->frtRefHeader.grbitFrt.fFrtRef;
						tempRecord.frtHeader.ref8 = castedPtr->frtRefHeader.ref8;
						tempRecord.rgb.resize(binDataRec.getRdPtr());
						auto copyData = binDataRec.getCurStaticData<char>() - binDataRec.getRdPtr();
						memcpy(tempRecord.rgb.data(), copyData, binDataRec.getRdPtr());
						proc.mandatory(tempRecord);
					}
				}
			}
		}
    for(auto i : m_arSORTDATA12)
        if(i != nullptr)
            proc.mandatory(*i);
    return true;
}

static const wchar_t* dynamicFilter(_UINT32 type)
{
	static const wchar_t* names[] = { L"", L"aboveAverage", L"belowAverage", L"", L"", L"", L"", L"", L"tomorrow", L"today", L"yesterday",
		L"nextWeek", L"thisWeek", L"lastWeek", L"nextMonth", L"thisMonth", L"lastMonth", L"nextQuarter", L"thisQuarter", L"lastQuarter",
		L"nextYear", L"thisYear", L"lastYear", L"yearToDate", L"Q1", L"Q2", L"Q3", L"Q4", L"M1", L"M2", L"M3", L"M4", L"M5", L"M6",
		L"M7", L"M8", L"M9", L"M10", L"M11", L"M12" };

	return type < sizeof(names) / sizeof(names[0]) ? names[type] : L"";
}
static void serializeOperands(std::wostream & stream, std::vector<std::pair<AFDOper*, std::wstring>> & operands, bool all_must_match)
{
	if (operands.empty()) return;

	bool list = true;
	for (size_t i = 0; i < operands.size(); ++i)
	{
		list = list && operands[i].first->isEqual();
	}
	// Two values of which both must match, or a pattern, isn't a choice from the list
	if (operands.size() < 3)
	{
		list = list && (operands.size() == 1 || !all_must_match);
		for (size_t i = 0; i < operands.size(); ++i)
		{
			list = list && operands[i].second.find_first_of(L"*?") == std::wstring::npos;
		}
	}
	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(list ? L"filters" : L"customFilters")
		{
			if (list)
			{
				for (size_t i = 0; i < operands.size(); ++i)
				{
					if (operands[i].first->isBlanks()) { CP_XML_ATTR(L"blank", 1); break; }
				}
			}
			else if (operands.size() > 1 && all_must_match)
			{
				CP_XML_ATTR(L"and", 1);
			}
			for (size_t i = 0; i < operands.size(); ++i)
			{
				if (!list)
				{
					operands[i].first->serialize(CP_XML_STREAM(), L"customFilter", operands[i].second);
				}
				else if (!operands[i].first->isBlanks())
				{
					CP_XML_NODE(L"filter")
					{
						CP_XML_ATTR(L"val", operands[i].first->getValue(operands[i].second));
					}
				}
			}
		}
	}
}
static void serializeNewer(std::wostream & stream, AutoFilter12 & rule, AutoFilter * filter)
{
	const std::wstring dynamic = rule.ft == 0 ? dynamicFilter(rule.cft) : L"";

	std::vector<std::pair<AFDOper*, std::wstring>> operands;
	for (size_t i = 0 ; i < rule.arAF12Criteries.size(); i++)
	{
		AF12Criteria * criteria = dynamic_cast<AF12Criteria *>(rule.arAF12Criteries[i].get());
		if (criteria && criteria->doper.isSet()) operands.push_back(std::make_pair(&criteria->doper, criteria->_str));
	}

	if (rule.ft == 0 && dynamic.empty() && rule.arDateGroupings.empty())
	{
		serializeOperands(stream, operands, filter && filter->wJoin == 0);
		return;
	}
	CP_XML_WRITER(stream)
	{
		if (rule.ft == 1 || rule.ft == 2)
		{
			DXFN12List * format = dynamic_cast<DXFN12List*>(rule.rgb.get());
			CP_XML_NODE(L"colorFilter")
			{
				if (format && format->dxfId_ >= 0)	CP_XML_ATTR(L"dxfId", format->dxfId_);
				if (rule.ft == 2)					CP_XML_ATTR(L"cellColor", 0);
			}
		}
		else if (rule.ft == 3)
		{
			AF12CellIcon * icon = dynamic_cast<AF12CellIcon*>(rule.rgb.get());
			const std::wstring name = icon ? CFMultistate::getSetName(icon->iIconSet) : L"";
			CP_XML_NODE(L"iconFilter")
			{
				CP_XML_ATTR(L"iconSet", name.empty() ? std::wstring(L"3Arrows") : name);
				if (!name.empty() && icon->iIcon < 5)	CP_XML_ATTR(L"iconId", icon->iIcon);
			}
		}
		else if (!dynamic.empty())
		{
			CP_XML_NODE(L"dynamicFilter")
			{
				CP_XML_ATTR(L"type", dynamic);

				AFDOper* first	= operands.size() > 0 ? operands[0].first : (filter && !filter->fTopN && filter->doper1.isSet() ? &filter->doper1 : nullptr);
				AFDOper* second	= operands.size() > 1 ? operands[1].first : (filter && !filter->fTopN && filter->doper2.isSet() ? &filter->doper2 : nullptr);

				if (first)	CP_XML_ATTR(L"val",		first->getValue(L""));
				if (second)	CP_XML_ATTR(L"maxVal",	second->getValue(L""));
			}
		}
		else
		{
			CP_XML_NODE(L"filters")
			{
				for (size_t i = 0; i < operands.size(); ++i)
				{
					if (operands[i].first->isBlanks()) { CP_XML_ATTR(L"blank", 1); break; }
				}
				for (size_t i = 0; i < operands.size(); ++i)
				{
					if (operands[i].first->isBlanks()) continue;
					CP_XML_NODE(L"filter")
					{
						CP_XML_ATTR(L"val", operands[i].first->getValue(operands[i].second));
					}
				}
				for (size_t i = 0; i < rule.arDateGroupings.size(); ++i)
				{
					static const wchar_t* names[] = { L"year", L"month", L"day", L"hour", L"minute", L"second" };
					const AutoFilter12::DateGrouping & date = rule.arDateGroupings[i];

					CP_XML_NODE(L"dateGroupItem")
					{
						for (int part = 0; part <= date.depth; ++part)
						{
							CP_XML_ATTR(names[part], date.parts[part]);
						}
						CP_XML_ATTR(L"dateTimeGrouping", names[date.depth]);
					}
				}
			}
		}
	}
}
void FilterColumn::serialize(std::wostream & stream, int column) const
{
	std::wstringstream content;
	AutoFilter12* rule = nullptr;
	bool hide = hidden;

	for (size_t i = 0; i < newer.size(); ++i)
	{
		if (newer[i]->fHideArrow) hide = true;
		if (newer[i]->ft != 0 || newer[i]->cft != 0 || newer[i]->cCriteria != 0 || newer[i]->cDateGroupings != 0) rule = newer[i];
	}
	if (rule)
	{
		serializeNewer(content, *rule, filter);
	}
	else if (filter && filter->fTopN)
	{
		CP_XML_WRITER(content)
		{
			CP_XML_NODE(L"top10")
			{
				if (!filter->fTop)		CP_XML_ATTR(L"top", 0);
				if (filter->fPercent)	CP_XML_ATTR(L"percent", 1);
				CP_XML_ATTR(L"val", filter->wTopN);
				if (filter->doper1.isSet())	CP_XML_ATTR(L"filterVal", filter->doper1.getValue(L""));
			}
		}
	}
	else if (filter)
	{
		std::vector<std::pair<AFDOper*, std::wstring>> operands;
		if (filter->doper1.isSet()) operands.push_back(std::make_pair(&filter->doper1, filter->str1));
		if (filter->doper2.isSet()) operands.push_back(std::make_pair(&filter->doper2, filter->str2));

		serializeOperands(content, operands, filter->wJoin == 0);
	}
	if (content.str().empty() && !hide) return;

	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(L"filterColumn")
		{
			CP_XML_ATTR(L"colId", column);
			if (hide) CP_XML_ATTR(L"hiddenButton", 1);

			CP_XML_STREAM() << content.str();
		}
	}
}
int AUTOFILTER::serialize(std::wostream & stream)
{
	if (m_AutoFilterInfo == NULL) return 0;

	AutoFilterInfo *info = dynamic_cast<AutoFilterInfo*>(m_AutoFilterInfo.get());
	
	std::map<std::wstring, std::vector<std::wstring>>::iterator it = global_info_->mapDefineNames.find(L"_xlnm._FilterDatabase");
	
	if (it == global_info_->mapDefineNames.end()) return 0;

	int count_columns = info->cEntries;
	
	size_t ind = global_info_->current_sheet;
	std::wstring ref;
	
	if (ind < it->second.size())
	{
		ref = it->second[ind];	//from current worksheet
	}

	if (ref.empty())
	{
		ref = it->second[0]; //from workbook
	}
	if (ref.empty()) return 0;

	std::wstring sheet_name = ind <= global_info_->sheets_info.size() ? global_info_->sheets_info[ind-1].name : L"";
	if (!sheet_name.empty())
	{
		int pos = ref.find(sheet_name);
		if (pos >= 0)
		{
			pos = ref.rfind(L"!");
			if (pos > 0)
				ref.erase(0, pos + 1);
		}
	}
	sheet_name = L"#REF";
	{
		int pos = ref.find(sheet_name);
		if (pos >= 0)
		{
			pos = ref.find(L"!");
			if (pos >= 0)
				ref.erase(0, pos + 1);
		}
	}

	CP_XML_WRITER(stream)    
    {
		CP_XML_NODE(L"autoFilter")
		{	
 			ref.erase(std::remove(ref.begin(), ref.end(), L'$'), ref.end());
			CP_XML_ATTR(L"ref", ref);
			const CellRangeRef cells(ref);

			std::map<int, FilterColumn> columns;
			for (size_t i = 0 ; i < m_arFilters.size(); i++)
			{
				AutoFilter * filter = dynamic_cast<AutoFilter*>(m_arFilters[i].get());
				if (filter) columns[filter->iEntry].filter = filter;
			}
			for (auto it = m_mapFilters12.begin(); it != m_mapFilters12.end(); ++it)
			{
				for (size_t j = 0 ; j < it->second.size(); j++)
				{
					AutoFilter12* filter = dynamic_cast<AutoFilter12*>(it->second[j].get());
					if (filter) columns[it->first].newer.push_back(filter);
				}
			}
			for (const std::pair<int, int>& button : hidden_buttons)
			{
				if (button.first == cells.getRowFirst() && button.second >= cells.getColumnFirst() && button.second <= cells.getColumnLast())
					columns[button.second - cells.getColumnFirst()].hidden = true;
			}
			for (auto it = columns.begin(); it != columns.end(); ++it)
			{
				it->second.serialize(CP_XML_STREAM(), it->first);
			}
			if (false == m_arSORTDATA12.empty())
			{
				if (SORTDATA12* sort = dynamic_cast<SORTDATA12*>(m_arSORTDATA12[0].get()))
				{
					sort->header_rows = 1;
					sort->serialize(CP_XML_STREAM());
				}
			}
		}
	}
	return 0;
}

} // namespace XLS

