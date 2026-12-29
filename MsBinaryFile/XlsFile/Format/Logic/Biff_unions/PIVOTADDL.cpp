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

#include "PIVOTADDL.h"

#include "../Biff_records/SXAddl.h"
#include "../../Auxiliary/HelpFunc.h"

namespace XLS
{
namespace
{
	const wchar_t* const pivot_filter_types[] = { L"unknown", L"count", L"percent", L"sum",
		L"captionEqual", L"captionNotEqual", L"captionBeginsWith", L"captionNotBeginsWith", L"captionEndsWith", L"captionNotEndsWith", L"captionContains", L"captionNotContains",
		L"captionGreaterThan", L"captionGreaterThanOrEqual", L"captionLessThan", L"captionLessThanOrEqual", L"captionBetween", L"captionNotBetween",
		L"valueEqual", L"valueNotEqual", L"valueGreaterThan", L"valueGreaterThanOrEqual", L"valueLessThan", L"valueLessThanOrEqual", L"valueBetween", L"valueNotBetween",
		L"dateEqual", L"dateOlderThan", L"dateNewerThan", L"dateBetween",
		L"tomorrow", L"today", L"yesterday", L"nextWeek", L"thisWeek", L"lastWeek", L"nextMonth", L"thisMonth", L"lastMonth",
		L"nextQuarter", L"thisQuarter", L"lastQuarter", L"nextYear", L"thisYear", L"lastYear", L"yearToDate", L"Q1", L"Q2", L"Q3", L"Q4",
		L"M1", L"M2", L"M3", L"M4", L"M5", L"M6", L"M7", L"M8", L"M9", L"M10", L"M11", L"M12",
		L"dateNotEqual", L"dateOlderThanOrEqual", L"dateNewerThanOrEqual", L"dateNotBetween" };
	const _INT32 pivot_filter_types_count = sizeof(pivot_filter_types) / sizeof(pivot_filter_types[0]);
	const _INT32 first_filter_period = 30; // the names of the periods are those of the cell filters too

	struct PivotFilter
	{
		SXAddl_SXCSXFilter12_SXDId				*id = NULL;
		SXAddl_SXCSXFilter12_SXDCaption			*name = NULL;
		SXAddl_SXCSXFilter12_SXDSXFilter		*info = NULL;
		SXAddl_SXCSXFilter12_SXDSXFilterDesc	*description = NULL;
		SXAddl_SXCSXFilter12_SXDSXFilterValue1	*value1 = NULL;
		SXAddl_SXCSXFilter12_SXDSXFilterValue2	*value2 = NULL;
		SXAddl_SXCSXFilter12_SXDXlsFilter		*cells = NULL;
		SXAddl_SXCSXFilter12_SXDXlsFilterValue1	*cells1 = NULL;
		SXAddl_SXCSXFilter12_SXDXlsFilterValue2	*cells2 = NULL;

		template<class T> static void find(T*& target, BiffStructurePtr content)
		{
			if (!target) target = dynamic_cast<T*>(content.get());
		}
		PivotFilter(const PIVOTADDL::_sxAddl& level)
		{
			for (const BaseObjectPtr& element : level.elements)
			{
				SXAddl* addl = dynamic_cast<SXAddl*>(element.get());
				if (!addl) continue;

				find(id, addl->content);		find(name, addl->content);		find(info, addl->content);
				find(description, addl->content);
				find(value1, addl->content);	find(value2, addl->content);
				find(cells, addl->content);		find(cells1, addl->content);	find(cells2, addl->content);
			}
		}
		bool valid() const
		{
			return id && info && info->sxft > 0 && info->sxft < pivot_filter_types_count;
		}
	};

	void serialize_filter_criterion(std::wostream & strm, const SXEZDoper& criterion, const std::wstring& text)
	{
		static const wchar_t* const operators[] = { L"", L"lessThan", L"equal", L"lessThanOrEqual", L"greaterThan", L"notEqual", L"greaterThanOrEqual" };

		CP_XML_WRITER(strm)
		{
			CP_XML_NODE(L"customFilter")
			{
				if (criterion.vts == 0x0e)
					CP_XML_ATTR(L"operator", L"notEqual");
				else if (criterion.grbitSign > 0 && criterion.grbitSign < 7 && criterion.grbitSign != 2 && criterion.vts != 0x0c)
					CP_XML_ATTR(L"operator", operators[criterion.grbitSign]);

				if (criterion.vts == 0x04)		CP_XML_ATTR(L"val", STR::double2short(criterion.number.data.value));
				else if (criterion.vts == 0x06)	CP_XML_ATTR(L"val", text);
				else							CP_XML_ATTR(L"val", L" ");
			}
		}
	}

	void serialize_filter_cells(std::wostream & strm, const PivotFilter& filter)
	{
		XlsFilter_Top10*	top10		= dynamic_cast<XlsFilter_Top10*>(filter.cells->data.get());
		XlsFilter_Criteria*	criteria	= dynamic_cast<XlsFilter_Criteria*>(filter.cells->data.get());

		const bool one = criteria && filter.cells->ccriteria > 0 && criteria->ezdoper1.vts != 0;
		const bool two = one && filter.cells->ccriteria > 1 && criteria->ezdoper2.vts != 0;
		const bool period = filter.info->sxft >= first_filter_period && filter.cells->cft >= 0x08 && filter.cells->cft <= 0x27;

		CP_XML_WRITER(strm)
		{
			CP_XML_NODE(L"autoFilter")
			{
				CP_XML_ATTR(L"ref", L"A1");
				if (top10 || one || period)
				{
					CP_XML_NODE(L"filterColumn")
					{
						CP_XML_ATTR(L"colId", 0);
						if (top10)
						{
							CP_XML_NODE(L"top10")
							{
								if (!top10->fTop)			CP_XML_ATTR(L"top", 0);
								if (top10->top10ft == 2)	CP_XML_ATTR(L"percent", 1);
								CP_XML_ATTR(L"val",			STR::double2short(top10->numTopN.data.value));
								CP_XML_ATTR(L"filterVal",	STR::double2short(top10->numTopN.data.value));
							}
						}
						else if (period)
						{
							CP_XML_NODE(L"dynamicFilter")
							{
								CP_XML_ATTR(L"type", pivot_filter_types[filter.cells->cft - 0x08 + first_filter_period]);
								if (one && criteria->ezdoper1.vts == 0x04)
									CP_XML_ATTR(L"val", STR::double2short(criteria->ezdoper1.number.data.value));
								if (two && criteria->ezdoper2.vts == 0x04)
									CP_XML_ATTR(L"maxVal", STR::double2short(criteria->ezdoper2.number.data.value));
							}
						}
						else
						{
							CP_XML_NODE(L"customFilters")
							{
								if (two && criteria->djoin1 == 1) CP_XML_ATTR(L"and", 1);

								serialize_filter_criterion(CP_XML_STREAM(), criteria->ezdoper1, filter.cells1 ? filter.cells1->stValue.string.value() : L"");
								if (two)
									serialize_filter_criterion(CP_XML_STREAM(), criteria->ezdoper2, filter.cells2 ? filter.cells2->stValue.string.value() : L"");
							}
						}
					}
				}
			}
		}
	}
}


PIVOTADDL::PIVOTADDL() : m_SXADDLCONDFMTS(NULL, -1), m_SXADDLSXFILTERS12(NULL, -1), current( &content)
{
	_sxAddl elm(NULL, 0);
	current->push_back(elm);
}

PIVOTADDL::~PIVOTADDL()
{
}

BaseObjectPtr PIVOTADDL::clone()
{
	return BaseObjectPtr(new PIVOTADDL(*this));
}


/*
PIVOTADDL = SXAddl_SXCView_SXDId *Continue_SxaddlSxString 
			[SXAddl_SXCView_SXDVer10Info] 
			[SXAddl_SXCView_SXDVer12Info] *SXADDLCALCMEMBER *SXADDLHIERARCHY *SXADDLFIELD *UNKNOWNFRT 
			[SXAddl_SXCView_SXDTableStyleClient] 
			[SXAddl_SXCView_SXDCompactRwHdr *Continue_SxaddlSxString] 
			[SXAddl_SXCView_SXDCompactColHdr *Continue_SxaddlSxString] 
			[SXAddl_SXCView_SXDVerUpdInv] 
			[SXADDLCONDFMTS] 
			[SXADDLSXFILTERS12] *SXAddl_SXCView_SXDVerUpdInv *SXAddl_SXCView_SXDSXPIIvmb 
			[SXAddl_SXCView_SXDVerUpdInv] SXAddl_SXCView_SXDEnd
*/

const bool PIVOTADDL::loadContent(BinProcessor& proc)
{
	bool result = false;
	int level = 0;
	while (true)
	{
		CFRecordType::TypeId type = proc.getNextRecordType();	

		if (type != rt_SXAddl) break;
	
		proc.optional<SXAddl>();

		SXAddl* addl = dynamic_cast<SXAddl*>(elements_.back().get());				
		if (!addl) continue;
		
		if (result && addl->bStartElement)
		{
			level++;
			_sxAddl elm(current, level); 

			current = &current->back().levels;
			
			current->push_back(elm);
		}
		
		result = true;
		
		if (level == 0 && addl->bEndElement)
		{
			elements_.pop_back(); //the end element isn't needed later
			continue;
		}
		else if (addl->bEndElement)
		{ 			
			level--;
			std::vector<_sxAddl> *current_old = current;
			
			_sxAddl & current_level = current->back();
			
			current = current_level.prev;			
			current_level.prev = NULL;

			if (level == 0)
			{
				switch(addl->sxc)
				{
					case 0x01:	
					case 0x17:
								m_arSXADDLFIELD.push_back(current_level);		break;
					case 0x02:	m_arSXADDLHIERARCHY.push_back(current_level);	break;
					case 0x03:	m_arSXADDLCALCMEMBER.push_back(current_level);	break;
					case 0x1a:	m_SXADDLCONDFMTS	= current_level;			break;
					case 0x1b:	m_arSXADDLCONDFMT.push_back(current_level);		break;
					case 0x1c:	m_SXADDLSXFILTERS12 = current_level;			break;
				}
			}			
			
			elements_.pop_back(); //the end element isn't needed later
			continue;
		}
		else if (level == 0)
		{
			switch(addl->sxd)
			{
				case 0x00: m_SXAddl_SXCView_SXDId				= addl->content;	break;
 				case 0x02: m_SXAddl_SXCView_SXDVer10Info		= addl->content;    break;
				case 0x19: m_SXAddl_SXCView_SXDVer12Info		= addl->content;    break;
				case 0x1E: m_SXAddl_SXCView_SXDTableStyleClient = addl->content;	break;
				case 0x21: m_SXAddl_SXCView_SXDCompactRwHdr		= addl->content;	break;
				case 0x22: m_SXAddl_SXCView_SXDCompactColHdr	= addl->content;	break;
			}
			if (addl->sxd == 0x00 || addl->sxd == 0x02 || addl->sxd == 0x19 || addl->sxd == 0x1e || addl->sxd == 0x21 || addl->sxd == 0x22)
			{
				elements_.pop_back();
				continue;
			}
		}

		current->back().elements.push_back(elements_.back());
		elements_.pop_back();
	}
	current = NULL;
	return result;
}

const bool PIVOTADDL::saveContent(BinProcessor& proc)
{
	if(m_SXAddl_SXCView_SXDId != nullptr)
	{
		SXAddl tempAddl;
		tempAddl.content = m_SXAddl_SXCView_SXDId;
		proc.mandatory(tempAddl);
	}
	if(m_SXAddl_SXCView_SXDVer10Info != nullptr)
	{
		SXAddl tempAddl;
		tempAddl.sxc = 0x00;
		tempAddl.sxd = 0x02;
		tempAddl.content = m_SXAddl_SXCView_SXDVer10Info;
		proc.mandatory(tempAddl);
	}
	if(m_SXAddl_SXCView_SXDTableStyleClient != nullptr)
	{
		SXAddl tempAddl;
		tempAddl.sxc = 0x00;
		tempAddl.sxd = 0x1E;
		tempAddl.content = m_SXAddl_SXCView_SXDTableStyleClient;
		proc.mandatory(tempAddl);
	}

	{
		SXAddl tempAddl;
		tempAddl.sxc = 0x00;
		tempAddl.sxd = 0xFF;
		tempAddl.bEndElement = true;
		proc.mandatory(tempAddl);//SXAddl_SXCView_SXDEnd
	}
	return true;
}

// The label, value and date filters of the fields
int PIVOTADDL::serialize_filters(std::wostream & strm)
{
	std::vector<PivotFilter> filters;
	for (const _sxAddl& level : m_SXADDLSXFILTERS12.levels)
	{
		PivotFilter filter(level);
		if (filter.valid() && filter.cells && filter.cells->data) filters.push_back(filter);
	}
	if (filters.empty()) return 0;

	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(L"filters")
		{
			CP_XML_ATTR(L"count", filters.size());
			for (const PivotFilter& filter : filters)
			{
				CP_XML_NODE(L"filter")
				{
					const bool label = filter.info->sxft >= 0x04 && filter.info->sxft <= 0x11;
					const bool value = filter.info->sxft <= 0x03 || (filter.info->sxft >= 0x12 && filter.info->sxft <= 0x19);

					CP_XML_ATTR(L"fld", filter.info->isxvd);
					if (label && filter.info->isxvdMProp >= 0)	CP_XML_ATTR(L"mpFld", filter.info->isxvdMProp);
					CP_XML_ATTR(L"type", pivot_filter_types[filter.info->sxft]);
					CP_XML_ATTR(L"evalOrder", -1);
					CP_XML_ATTR(L"id", filter.id->dwFilterid);
					if (value && filter.info->isxthMeasure >= 0)		CP_XML_ATTR(L"iMeasureHier", filter.info->isxthMeasure);
					else if (value && filter.info->isxdiMeasure >= 0)	CP_XML_ATTR(L"iMeasureFld", filter.info->isxdiMeasure);
					if (filter.name)		CP_XML_ATTR(L"name",			filter.name->stName.string.value());
					if (filter.description)	CP_XML_ATTR(L"description",		filter.description->stDescription.string.value());
					if (filter.value1)		CP_XML_ATTR(L"stringValue1",	filter.value1->stValue.string.value());
					if (filter.value2)		CP_XML_ATTR(L"stringValue2",	filter.value2->stValue.string.value());

					serialize_filter_cells(CP_XML_STREAM(), filter);
				}
			}
		}
	}
	return 0;
}

} // namespace XLS

