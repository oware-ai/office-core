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

#include "PROTECTION_COMMON.h"

#include "../Biff_records/Protect.h"
#include "../Biff_records/ScenarioProtect.h"
#include "../Biff_records/ObjProtect.h"
#include "../Biff_records/Password.h"

#include "../../../../../OfficeCryptReader/source/CryptTransform.h"

namespace XLS
{

PROTECTION_COMMON::PROTECTION_COMMON()
{
}

PROTECTION_COMMON::~PROTECTION_COMMON()
{
}

BaseObjectPtr PROTECTION_COMMON::clone()
{
	return BaseObjectPtr(new PROTECTION_COMMON(*this));
}


// PROTECTION_COMMON = [Protect] [ScenarioProtect] [ObjProtect] [Password]
const bool PROTECTION_COMMON::loadContent(BinProcessor& proc)
{
	if (proc.optional<Protect>())
	{
		m_Protect = elements_.back();
		elements_.pop_back();
	}
	if (proc.optional<ScenarioProtect>())
	{
		m_ScenarioProtect = elements_.back();
		elements_.pop_back();
	}
	if (proc.optional<ObjProtect>())
	{
		m_ObjProtect = elements_.back();
		elements_.pop_back();
	}
	if (proc.optional<Password>())
	{
		m_Password = elements_.back();
		elements_.pop_back();

		////test
		//Password* passw = dynamic_cast<Password*>(m_Password.get());

		//CRYPT::_ecmaWriteProtectData data;
		//data.hashValue = std::string(passw->wPassword.begin(), passw->wPassword.end());

		//CRYPT::ECMAWriteProtect protect;
		//protect.SetCryptData(data);
		//protect.SetPassword(L"123");

		//bool res = protect.VerifyWrike();
	}

	return m_Protect || m_ScenarioProtect || m_ObjProtect || m_Password;
}

const bool PROTECTION_COMMON::saveContent(BinProcessor& proc)
{
    if(m_Protect != nullptr)
        proc.mandatory(*m_Protect);
    if(m_ScenarioProtect != nullptr)
        proc.mandatory(*m_ScenarioProtect);
    if(m_ObjProtect != nullptr)
        proc.mandatory(*m_ObjProtect);
    if(m_Password != nullptr)
        proc.mandatory(*m_Password);
    return true;
}

int PROTECTION_COMMON::serialize (std::wostream & _stream)
{
	return serialize(_stream, NULL, false);
}

int PROTECTION_COMMON::serialize (std::wostream & _stream, const EnhancedProtection* allowed, bool chart_sheet)
{
	Protect			*protect	= dynamic_cast<Protect*>		(m_Protect.get());
	Password		*password	= dynamic_cast<Password*>		(m_Password.get());
	ScenarioProtect	*scenario	= dynamic_cast<ScenarioProtect*>(m_ScenarioProtect.get());
	ObjProtect		*object		= dynamic_cast<ObjProtect*>		(m_ObjProtect.get());

	CP_XML_WRITER(_stream)    
	{
		CP_XML_NODE(L"sheetProtection") 
		{
			if (password)
			{
                CP_XML_ATTR(L"password", password->wPassword);
			}
			if (protect)
			{
                CP_XML_ATTR(chart_sheet ? L"content" : L"sheet", (protect->fLock ? 1 : 0));
			}
			if (object)
			{
                CP_XML_ATTR(L"objects", (object->fLockObj ? 1 : 0));
			}
			if (scenario && !chart_sheet)
			{
                CP_XML_ATTR(L"scenarios", (scenario->fScenProtect ? 1 : 0));
			}
			if (allowed && !chart_sheet)
			{
				// what may still be done, everything but selecting is locked by default
				if (allowed->iprotFormatCells)			CP_XML_ATTR(L"formatCells", 0);
				if (allowed->iprotFormatColumns)		CP_XML_ATTR(L"formatColumns", 0);
				if (allowed->iprotFormatRows)			CP_XML_ATTR(L"formatRows", 0);
				if (allowed->iprotInsertColumns)		CP_XML_ATTR(L"insertColumns", 0);
				if (allowed->iprotInsertRows)			CP_XML_ATTR(L"insertRows", 0);
				if (allowed->iprotInsertHyperlinks)		CP_XML_ATTR(L"insertHyperlinks", 0);
				if (allowed->iprotDeleteColumns)		CP_XML_ATTR(L"deleteColumns", 0);
				if (allowed->iprotDeleteRows)			CP_XML_ATTR(L"deleteRows", 0);
				if (!allowed->iprotSelLockedCells)		CP_XML_ATTR(L"selectLockedCells", 1);
				if (allowed->iprotSort)					CP_XML_ATTR(L"sort", 0);
				if (allowed->iprotAutoFilter)			CP_XML_ATTR(L"autoFilter", 0);
				if (allowed->iprotPivotTables)			CP_XML_ATTR(L"pivotTables", 0);
				if (!allowed->iprotSelUnlockedCells)	CP_XML_ATTR(L"selectUnlockedCells", 1);
			}
		}
		
	}
	return 0;
}

} // namespace XLS

