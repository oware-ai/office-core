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

#include "AFDOper.h"

namespace XLS
{


BiffStructurePtr AFDOper::clone()
{
	return BiffStructurePtr(new AFDOper(*this));
}

AFDOper::AFDOper()
{	
	m_bAutoFilter	= true;
	vt				= 0xff;
	grbitSign		= 0xff;
}

AFDOper::AFDOper(bool bAutoFilter)
{
	m_bAutoFilter = bAutoFilter;
}


AFDOper::~AFDOper()
{
}


void AFDOper::load(CFRecord& record)
{
	record >> vt >> grbitSign;

	switch(vt)
	{
		case  0x02:
		{
			record >> vtValueRk;
		}break;
		case  0x04:
		{
			record >> vtValueNum;
		}break;
		case  0x06:
		{
			vtValueStr.m_bAutoFilter = m_bAutoFilter;
			record >> vtValueStr;
		}break;
		case  0x08:
		{
			record >> vtValueBool;
		}break;
		case 0x0C:	//All blanks are matched.
		case 0x0E:	//All non-blanks are matched.
		case 0x00:
		default:
		{
			record.skipNunBytes(8);
		}break;
	}
}

void AFDOper::save(CFRecord& record)
{
    record << vt << grbitSign;
    switch(vt)
    {
        case  0x02:
        {
            record << vtValueRk;
        }break;
        case  0x04:
        {
            record << vtValueNum;
        }break;
        case  0x06:
        {
            vtValueStr.m_bAutoFilter = m_bAutoFilter;
            record << vtValueStr;
        }break;
        case  0x08:
        {
            record << vtValueBool;
        }break;
        case 0x0C:	//All blanks are matched.
        case 0x0E:	//All non-blanks are matched.
        case 0x00:
        default:
        {
            record.reserveNunBytes(8);
        }break;
    }
}

std::wstring AFDOper::getValue(const std::wstring &str) const
{
	switch (vt)
	{
		case 0x02:
		{
			double number = 0;
			if (vtValueRk.rk & 2)
			{
				number = ((_INT32)vtValueRk.rk) >> 2;
			}
			else
			{
				const _UINT64 bits = ((_UINT64)(vtValueRk.rk & 0xFFFFFFFC)) << 32;
				memcpy(&number, &bits, sizeof(number));
			}
			return STR::double2short((vtValueRk.rk & 1) ? number / 100. : number);
		}
		case 0x04:	return STR::double2short(vtValueNum.val);
		case 0x06:	return str;
		case 0x08:	return vtValueBool.bes == 1 ? L"1" : L"0";
		case 0x0C:
		case 0x0E:	return L" ";
		default:	return L"";
	}
}
int AFDOper::serialize(std::wostream & strm, const std::wstring &node_name, const std::wstring &val)
{
	if (!isSet()) return 0;

	static const wchar_t* operators[] = { L"", L"lessThan", L"", L"lessThanOrEqual", L"greaterThan", L"notEqual", L"greaterThanOrEqual" };

	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(node_name)
		{
			if (vt == 0x0E)
				CP_XML_ATTR(L"operator", L"notEqual");
			else if (!isEqual() && grbitSign < 7)
				CP_XML_ATTR(L"operator", operators[grbitSign]);

			CP_XML_ATTR(L"val", getValue(val));
		}
	}
	return 1;
}

} // namespace XLS

