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

#include "CFVO.h"

namespace XLS
{


BiffStructurePtr CFVO::clone()
{
	return BiffStructurePtr(new CFVO(*this));
}


void CFVO::load(CFRecord& record)
{
	record >> cfvoType;
	fmla.load(record);
		// The lowest and the highest value have no number
	if (!fmla.getCCE() && cfvoType != 2 && cfvoType != 3)
	{
		record >> numValue;
	}
}

int CFVO::serialize(std::wostream & stream, bool atThreshold)
{
	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(L"cfvo")
		{
			switch (cfvoType)
			{
				case 2:	CP_XML_ATTR(L"type", L"min");			break;
				case 3:	CP_XML_ATTR(L"type", L"max");			break;
				case 4:	CP_XML_ATTR(L"type", L"percent");		break;
				case 5:	CP_XML_ATTR(L"type", L"percentile");	break;
				case 7:	CP_XML_ATTR(L"type", L"formula");		break;
				default: CP_XML_ATTR(L"type", L"num");			break;
			}
			if (fmla.getCCE())
				CP_XML_ATTR(L"val", fmla.getAssembledFormula());
			else if (cfvoType != 2 && cfvoType != 3)
				CP_XML_ATTR(L"val", STR::double2short(numValue));

			if (!atThreshold)
				CP_XML_ATTR(L"gte", 0);
		}
	}
	return 0;
}
void CFVO::save(CFRecord& record)
{
    record << cfvoType;
    if(!fmla.rgce.sequence.empty())
    {
        fmla.save(record);
    }
	else
		record.reserveNunBytes(2);
	if(cfvoType != 2 && cfvoType != 3)
    {
        record << numValue;
    }
}


} // namespace XLS

