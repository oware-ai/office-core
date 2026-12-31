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

#include "PIVOTFORMAT.h"
#include "PIVOTRULE.h"

#include "../Biff_records/SxFormat.h"
#include "../Biff_records/SxDXF.h"

namespace XLS
{


PIVOTFORMAT::PIVOTFORMAT()
{
}


PIVOTFORMAT::~PIVOTFORMAT()
{
}


BaseObjectPtr PIVOTFORMAT::clone()
{
	return BaseObjectPtr(new PIVOTFORMAT(*this));
}

// PIVOTFORMAT = SxFormat PIVOTRULE [SxDXF]
const bool PIVOTFORMAT::loadContent(BinProcessor& proc)
{
	global_info_ = proc.getGlobalWorkbookInfo();
	if(!proc.mandatory<SxFormat>())
	{
		return false;
	}
	m_SxFormat = elements_.back();
	elements_.pop_back();

	if (proc.mandatory<PIVOTRULE>())
	{
		m_PIVOTRULE = elements_.back();
		elements_.pop_back();
	}
	if (proc.optional<SxDXF>())
	{
		m_SxDXF = elements_.back();
		elements_.pop_back();

		// now, because the styles are written before the pivot tables
		if (SxDXF* dxf = dynamic_cast<SxDXF*>(m_SxDXF.get()))
		{
			std::wstringstream text;
			dxf->dxfn.serialize(text);
			dxf_id_ = global_info_->RegistrDxfn(text.str());
		}
	}

	return true;
}

int PIVOTFORMAT::serialize(std::wostream & strm)
{
	SxFormat* format = dynamic_cast<SxFormat*>(m_SxFormat.get());
	if (!format || !m_PIVOTRULE) return 0;

	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(L"format")
		{
			if (format->rlType == 0)	CP_XML_ATTR(L"action", L"blank");
			if (dxf_id_ >= 0)			CP_XML_ATTR(L"dxfId", dxf_id_);

			m_PIVOTRULE->serialize(CP_XML_STREAM());
		}
	}
	return 0;
}

const bool PIVOTFORMAT::saveContent(BinProcessor& proc)
{
    if(m_SxFormat == nullptr)
        return false;
    if(m_SxDXF != nullptr)
    {
        CFRecord tempRecord(rt_SxDXF, proc.getGlobalWorkbookInfo());
        auto castedPtr = static_cast<SxDXF*>(m_SxDXF.get());
        castedPtr->writeFields(tempRecord);
        auto castedFormat = static_cast<SxFormat*>(m_SxFormat.get());
        castedFormat->cbData = tempRecord.getRdPtr();
        //calculating m_SxDXF.cbData
    }
    proc.mandatory(*m_SxFormat);
    if(m_PIVOTRULE != nullptr)
        proc.mandatory(*m_PIVOTRULE);
    if(m_SxDXF != nullptr)
        proc.mandatory(*m_SxDXF);
    return true;
}

} // namespace XLS

