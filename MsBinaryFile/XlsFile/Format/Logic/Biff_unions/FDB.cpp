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

#include <iomanip>
#include <sstream>

#include "FDB.h"
#include "../Biff_records/SXNum.h"
#include "../../Auxiliary/HelpFunc.h"

#include "SXFMLA_bu.h"
#include "SXOPER.h"
#include "SXRANGE.h"
#include "PIVOTTH.h"
#include "../Biff_records/SXVDTEx.h"
#include "../Biff_records/SXFDB.h"
#include "../Biff_records/SXFDBType.h"
#include "../Biff_records/SxIsxoper.h"
#include "../Biff_records/SXTH.h"

namespace XLS
{
//  (*GRPSXOPER [SXRANGE / *(SxIsxoper *Continue)])
class Parenthesis_FDB: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_FDB)
public:
	Parenthesis_FDB(int count = 0)
	{
		m_count = count;
	}
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_FDB(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if (m_count < 1) { return false; }

		proc.repeated<SXOPER>(0, m_count);

		if (!proc.optional<SXRANGE>())
		{
			proc.repeated<SxIsxoper>(0, 0);
		}
		return true;
	};
private:
	int m_count;
};

FDB::FDB()
{
	bString		= false;
	bDate		= false;
	bNumber		= false;
	bEmpty		= false;
	bInteger	= false;
	bBool		= false;
}

FDB::~FDB()
{
}

BaseObjectPtr FDB::clone()
{
	return BaseObjectPtr(new FDB(*this));
}

// FDB			= SXFDB SXFDBType [SXFMLA / (*GRPSXOPER [SXRANGE / *(SxIsxoper *Continue)])] *SRCSXOPER
// SXRANGE		= SXOPER
// SRCSXOPER	= SXOPER

const bool FDB::loadContent(BinProcessor& proc)
{
	global_info = proc.getGlobalWorkbookInfo();

	if(!proc.mandatory<SXFDB>())
	{
		return false;
	}
	m_SXFDB = elements_.back(); elements_.pop_back();
	
	SXFDB*	fdb	= dynamic_cast<SXFDB*>(m_SXFDB.get());

	if(proc.mandatory<SXFDBType>())
	{
		m_SXFDBType = elements_.back();
		elements_.pop_back();
	}

	if(proc.optional<SXFMLA>())
	{
		m_SXFMLA = elements_.back();
		elements_.pop_back();
	}
	else
	{
		Parenthesis_FDB parenthesis_FDB(fdb->csxoper);
		
		if (proc.optional(parenthesis_FDB))
		{
			int count = elements_.size();

			while(count > 0)
			{
				SXOPER	* operatr	= dynamic_cast<SXOPER*>	(elements_.front().get());
				if (operatr)
				{
					m_arGRPSXOPER.push_back(elements_.front());

					//bString	|= operatr->bString;
					//bDate	|= operatr->bDate;
					//bNumber	|= operatr->bNumber;
					//bEmpty	|= operatr->bEmpty;
				}
				else
				{
					SXRANGE *range = dynamic_cast<SXRANGE*>	(elements_.front().get());
					if (range)
						m_SXRANGE = elements_.front();
					else
					{
						SxIsxoper * isOper = dynamic_cast<SxIsxoper*> (elements_.front().get());
						if (isOper)
							m_arSxIsxoper.push_back(elements_.front());
					}
				}
				elements_.pop_front();
				count--;
			}
		}
	}
	
	// without a list of its own the values that follow the last field are those of the rows
	int count = (fdb->fAllAtoms || fdb->catm > 0) ? proc.repeated<SXOPER>(0, 0) : 0;
	while(count--)
	{
		m_arSRCSXOPER.push_back(elements_.front());	elements_.pop_front();
		
		add_value(m_arSRCSXOPER.back());
	}	

	return true;
}
void FDB::add_value(BaseObjectPtr item)
{
	SXOPER* value = dynamic_cast<SXOPER*>(item.get());
	if (!value) return;

	bString	|= value->bString;
	bDate	|= value->bDate;
	bNumber	|= value->bNumber;
	bEmpty	|= value->bEmpty;
	bInteger|= value->bInteger;
	bBool	|= value->bBool;

	if (SXNum* num = dynamic_cast<SXNum*>(value->m_element.get()))
	{
		const double number = num->num.data.value;
		if (!min_number || number < *min_number) min_number = number;
		if (!max_number || number > *max_number) max_number = number;
	}
	else if (value->bDate)
	{
		if (value->value.size() != 19 || value->value.substr(10) != L"T00:00:00") whole_days = false;

		// year first, so that they sort as text
		if (min_date.empty() || value->value < min_date) min_date = value->value;
		if (max_date.empty() || value->value > max_date) max_date = value->value;
	}
}
const bool FDB::saveContent(BinProcessor& proc)
{
	if(m_SXFDB == nullptr)
		return false;
	proc.mandatory(*m_SXFDB);
	if(m_SXFDBType != nullptr)
		proc.mandatory(*m_SXFDBType);
	else
		proc.mandatory<SXFDBType>();
	if(m_SXFMLA != nullptr)
		proc.mandatory(*m_SXFMLA);
	else
	{
		for(auto i : m_arGRPSXOPER)
			if(i != nullptr)
				proc.mandatory(*i);
		if(m_SXRANGE != nullptr)
			proc.mandatory(*m_SXRANGE);
		else
			for(auto i : m_arSxIsxoper)
				if(i != nullptr)
					proc.mandatory(*i);
	}
	for(auto i : m_arSRCSXOPER)
		if(i != nullptr)
			proc.mandatory(*i);
	return true;
}

// yyyy-mm-ddT00:00:00
static std::wstring next_day(const std::wstring& last)
{
	int year = std::stoi(last.substr(0, 4)), month = std::stoi(last.substr(5, 2)), day = std::stoi(last.substr(8, 2));

	static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	const bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;

	if (++day > days[month - 1] + (month == 2 && leap ? 1 : 0))
	{
		day = 1;
		if (++month > 12) { month = 1; ++year; }
	}
	std::wstringstream text;
	text << std::setfill(L'0') << std::setw(4) << year << L"-" << std::setw(2) << month << L"-" << std::setw(2) << day << L"T00:00:00";
	return text.str();
}

int FDB::serialize(std::wostream & strm, bool bSql, bool bDBB)
{
	SXFDB*		fdb			= dynamic_cast<SXFDB*>(m_SXFDB.get());
	SXFDBType*	fdb_type	= dynamic_cast<SXFDBType*>(m_SXFDBType.get());

	if (!fdb || !fdb_type) return 0;
	
	global_info->arPivotCacheSxNames.push_back(fdb->stFieldName.value());

	if (false == bSql)
		fdb_type->wTypeSql = global_info->RegisterNumFormat(fdb_type->wTypeSql, L""); // return update

	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(L"cacheField")
		{ 
			CP_XML_ATTR(L"name", fdb->stFieldName.value());
			
			if (bSql)
			{
				if (fdb_type->wTypeSql > 0)
					CP_XML_ATTR(L"sqlType", fdb_type->wTypeSql);
				CP_XML_ATTR(L"numFmtId", 0);	
			}
			else
			{
				CP_XML_ATTR(L"numFmtId", fdb_type->wTypeSql);	 // TODO ->used
			}
			if (m_SXVDTEx)
			{
				SXVDTEx *olap_info = dynamic_cast<SXVDTEx*>(m_SXVDTEx.get());
				if ((olap_info) && (olap_info->isxth >= 0) && (static_cast<size_t>(olap_info->isxth) < m_arPIVOTTH.size()))
				{					
					PIVOTTH* ht = dynamic_cast<PIVOTTH*>(m_arPIVOTTH[olap_info->isxth].get());
					SXTH* sxTH = ht ? dynamic_cast<SXTH*>(ht->m_SXTH.get()) : NULL;
					if (sxTH)
					{
						CP_XML_ATTR(L"caption", sxTH->stDisplay.value());
					}
					
					CP_XML_ATTR(L"hierarchy", olap_info->isxth);	
					CP_XML_ATTR(L"level", olap_info->isxtl);	
				}
			}
			if (m_arSRCSXOPER.empty() && m_arGRPSXOPER.empty() == false)
			{
				CP_XML_ATTR(L"databaseField", 0);	
			}
			if(m_SXFMLA)
			{
				SXFMLA* Formula = dynamic_cast<SXFMLA*>(m_SXFMLA.get());
				if (Formula)
					Formula->serialize_attr(CP_GET_XML_NODE());
			}

			const bool items = !m_arSRCSXOPER.empty() && (bDBB || (!bDBB && bSql) || !m_arGRPSXOPER.empty());
			const bool numbers = bNumber || bInteger;

			if (items || bString || bDate || numbers || bEmpty || bBool)
			{
				CP_XML_NODE(L"sharedItems")
				{
					// from the values themselves, the flags of the record are often wrong
					const bool text = bString || bBool;

					if (!text && !bEmpty)			CP_XML_ATTR(L"containsSemiMixedTypes", 0);
					if (!text && !numbers)			CP_XML_ATTR(L"containsNonDate", 0);
					if (bDate)						CP_XML_ATTR(L"containsDate", 1);
					if (!text)						CP_XML_ATTR(L"containsString", 0);
					if (bEmpty)						CP_XML_ATTR(L"containsBlank", 1);
					if ((text && (bDate || numbers)) || (bDate && numbers))
													CP_XML_ATTR(L"containsMixedTypes", 1);
					if (numbers)					CP_XML_ATTR(L"containsNumber", 1);
					if (bInteger && !bNumber)		CP_XML_ATTR(L"containsInteger", 1);

					if (bDate)
					{
						CP_XML_ATTR(L"minDate", min_date);
						CP_XML_ATTR(L"maxDate", whole_days ? next_day(max_date) : max_date); // the end of a range of whole days isn't part of it
					}
					else if (numbers && min_number && max_number)
					{
						CP_XML_ATTR(L"minValue", STR::double2short(*min_number));
						CP_XML_ATTR(L"maxValue", STR::double2short(*max_number));
					}
					if (items)
					{
						CP_XML_ATTR(L"count", m_arSRCSXOPER.size());

						for (size_t i = 0; i < m_arSRCSXOPER.size(); i++)
						{
							if (m_arSRCSXOPER[i])
								m_arSRCSXOPER[i]->serialize(CP_XML_STREAM());
						}
					}
				}
			}

			if (!m_arGRPSXOPER.empty())
			{
				CP_XML_NODE(L"fieldGroup")
				{
					if (fdb->fHasParent)
					{
						CP_XML_ATTR(L"par", fdb->ifdbParent);	
						CP_XML_ATTR(L"base", index);						
					}
					else
						CP_XML_ATTR(L"base", fdb->ifdbBase);						

					if (m_SXRANGE)
						m_SXRANGE->serialize(CP_XML_STREAM());
					
					CP_XML_NODE(L"groupItems")
					{
						CP_XML_ATTR(L"count", m_arGRPSXOPER.size());	
						for (size_t i = 0; i < m_arGRPSXOPER.size(); i++)
						{
							if (m_arGRPSXOPER[i])
							{
								m_arGRPSXOPER[i]->serialize(CP_XML_STREAM());
							}
						}
					}
				}
			}
		}
	}
	
	return 0;
}

int FDB::serialize_record(std::wostream & strm)
{
	SXFDB*		fdb			= dynamic_cast<SXFDB*>(m_SXFDB.get());
	SXFDBType*	fdb_type	= dynamic_cast<SXFDBType*>(m_SXFDBType.get());

	if (!fdb || !fdb_type) return 0;

	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(L"r")
		{ 
			for (size_t i = 0; i < m_arSRCSXOPER.size(); i++)
			{
				SXOPER* oper = dynamic_cast<SXOPER*>(m_arSRCSXOPER[i].get());
				if (!oper) continue;

				oper->serialize_record(CP_XML_STREAM());
			}
		}
	}
	return 0;
}

} // namespace XLS

