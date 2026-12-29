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

#include "PIVOTRULE.h"
#include "PRFILTER.h"
#include "../Biff_records/SxRule.h"
#include "../Biff_records/SxFilt.h"
#include "../Biff_records/SxItm.h"
#include "../Biff_structures/CellRangeRef.h"

namespace XLS
{
PIVOTRULE::PIVOTRULE()
{
}

PIVOTRULE::~PIVOTRULE()
{
}

BaseObjectPtr PIVOTRULE::clone()
{
	return BaseObjectPtr(new PIVOTRULE(*this));
}

// PIVOTRULE = SxRule *PRFILTER
const bool PIVOTRULE::loadContent(BinProcessor& proc)
{
	if(!proc.mandatory<SxRule>())
	{
		return false;
	}
	m_SxRule = elements_.back();
	elements_.pop_back();

	int count = proc.repeated<PRFILTER>(0, 0);
	while(count--)
	{
		m_arPRFILTER.push_back(elements_.front());	elements_.pop_front();
	}

	return true;
}

int PIVOTRULE::serialize(std::wostream & strm)
{
	SxRule* rule = dynamic_cast<SxRule*>(m_SxRule.get());
	if (!rule) return 0;

	static const wchar_t* types[] = {L"none", L"normal", L"data", L"all", L"origin", L"button", L"topRight"};
	static const std::pair<int, const wchar_t*> subtotals[] = {
		{0x0002, L"defaultSubtotal"}, {0x0004, L"sumSubtotal"}, {0x0008, L"countASubtotal"}, {0x0010, L"avgSubtotal"},
		{0x0020, L"maxSubtotal"}, {0x0040, L"minSubtotal"}, {0x0080, L"productSubtotal"}, {0x0100, L"countSubtotal"},
		{0x0200, L"stdDevSubtotal"}, {0x0400, L"stdDevPSubtotal"}, {0x0800, L"varSubtotal"}, {0x1000, L"varPSubtotal"}};

	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(L"pivotArea")
		{
			if (rule->isxvd != 0xff)
				CP_XML_ATTR(L"field", rule->isxvd == 0xfe ? -2 : (int)rule->isxvd);
			if (rule->sxrType != 1 && rule->sxrType < 7)
				CP_XML_ATTR(L"type", types[rule->sxrType]);

			if (!rule->fDataOnly)	CP_XML_ATTR(L"dataOnly", 0);
			if (rule->fLabelOnly)	CP_XML_ATTR(L"labelOnly", 1);
			if (rule->fGrandRw)		CP_XML_ATTR(L"grandRow", 1);
			if (rule->fGrandCol)	CP_XML_ATTR(L"grandCol", 1);
			if (rule->fCacheBased)	CP_XML_ATTR(L"cacheIndex", 1);
			CP_XML_ATTR(L"outline", 0);

			if (rule->fPart)
				CP_XML_ATTR(L"offset", CellRangeRef(CellRef(rule->irwFirst, rule->icolFirst, true, true), CellRef(rule->irwLast, rule->icolLast, true, true)).toString());
			if (rule->sxrType == 5)
			{
				if (rule->sxaxisRw)			CP_XML_ATTR(L"axis", L"axisRow");
				else if (rule->sxaxisCol)	CP_XML_ATTR(L"axis", L"axisCol");
				else if (rule->sxaxisPage)	CP_XML_ATTR(L"axis", L"axisPage");
				else if (rule->sxaxisData)	CP_XML_ATTR(L"axis", L"axisValues");
			}
			CP_XML_ATTR(L"fieldPosition", (int)rule->iDim);

			if (!m_arPRFILTER.empty())
			{
				CP_XML_NODE(L"references")
				{
					CP_XML_ATTR(L"count", m_arPRFILTER.size());
					for (const BaseObjectPtr& element : m_arPRFILTER)
					{
						PRFILTER* filter = dynamic_cast<PRFILTER*>(element.get());
						SxFilt* field = filter ? dynamic_cast<SxFilt*>(filter->m_SxFilt.get()) : NULL;
						if (!field) continue;

						std::vector<int> items;
						if (SxItm* list = dynamic_cast<SxItm*>(filter->m_SxItm.get()))
						{
							for (unsigned short item : list->rgisxvi)
								if (item != 0x7fff) items.push_back(item); // else no item
						}
						CP_XML_NODE(L"reference")
						{
							CP_XML_ATTR(L"field", field->isxvd < 0 ? std::wstring(L"4294967294") : std::to_wstring(field->isxvd));
							CP_XML_ATTR(L"count", items.size());
							if (!field->fSelected) CP_XML_ATTR(L"selected", 0);
							for (const auto& subtotal : subtotals)
								if (field->grbitSbt & subtotal.first) CP_XML_ATTR(subtotal.second, 1);

							for (int item : items)
							{
								CP_XML_NODE(L"x")
								{
									CP_XML_ATTR(L"v", item);
								}
							}
						}
					}
				}
			}
		}
	}
	return 0;
}

const bool PIVOTRULE::saveContent(BinProcessor& proc)
{
    if(m_SxRule == nullptr)
        return false;
    proc.mandatory(*m_SxRule);
    for(auto i : m_arPRFILTER)
        if(i != nullptr)
            proc.mandatory(*i);
    return true;
}

} // namespace XLS

