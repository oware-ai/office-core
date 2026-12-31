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

#include "CFMultistate.h"
#include "../../../../Common/Utils/simple_xml_writer.h"

namespace XLS
{

BiffStructurePtr CFMultistate::clone()
{
	return BiffStructurePtr(new CFMultistate(*this));
}

void CFMultistate::load(CFRecord& record)
{
	record.skipNunBytes(2); // unused
	record.skipNunBytes(1); // reserved
	record >> cStates >> iIconSet;
	
	unsigned char flags = 0;
	record >> flags;
	fIconOnly = GETBIT(flags, 0);
	fReverse = GETBIT(flags, 2);

	for(unsigned char i = 0; i < cStates; ++i)
	{
		CFMStateItemPtr item(new CFMStateItem);
		item->load(record);
		rgStates.push_back(item);
	}
}

void CFMultistate::save(CFRecord& record)
{
    record.reserveNunBytes(3);
    cStates = rgStates.size();
    record << cStates << iIconSet;
    unsigned char flags = 0;
    SETBIT(flags, 0, fIconOnly);
    SETBIT(flags, 2, fReverse);
    record << flags;
    for (auto i : rgStates)
        if(i != nullptr)
            i->save(record);
}

std::wstring CFMultistate::getSetName(_UINT32 set)
{
	static const wchar_t* names[] = { L"3Arrows", L"3ArrowsGray", L"3Flags", L"3TrafficLights1", L"3TrafficLights2", L"3Signs",
		L"3Symbols", L"3Symbols2", L"4Arrows", L"4ArrowsGray", L"4RedToBlack", L"4Rating", L"4TrafficLights",
		L"5Arrows", L"5ArrowsGray", L"5Rating", L"5Quarters" };

	return set < sizeof(names) / sizeof(names[0]) ? names[set] : L"";
}
int CFMultistate::serialize(std::wostream & stream)
{
	CP_XML_WRITER(stream)    
	{
		CP_XML_NODE(L"iconSet")
		{
			const std::wstring name = getSetName(iIconSet);

			if (!name.empty() && name != L"3TrafficLights1")
				CP_XML_ATTR(L"iconSet", name);
			if (fIconOnly)
				CP_XML_ATTR(L"showValue", 0);
			if (fReverse)
				CP_XML_ATTR(L"reverse", 1);	

			for (size_t i = 0; i < rgStates.size(); i ++)
			{
				rgStates[i]->cfvo.serialize(CP_XML_STREAM(), (bool)rgStates[i]->fEqual);
			}
		}
	}
	return 0;
}

} // namespace XLS

