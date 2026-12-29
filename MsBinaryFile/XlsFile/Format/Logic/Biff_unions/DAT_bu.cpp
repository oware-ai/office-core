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

#include "DAT.h"
#include "ATTACHEDLABEL.h"
#include "LD.h"
#include "../Biff_records/Dat.h"
#include "../Biff_records/Begin.h"
#include "../Biff_records/End.h"

namespace XLS
{


DAT::DAT()
{
}


DAT::~DAT()
{
}


BaseObjectPtr DAT::clone()
{
	return BaseObjectPtr(new DAT(*this));
}


// DAT = Dat Begin LD End
const bool DAT::loadContent(BinProcessor& proc)
{
	if(!proc.mandatory<Dat>())
	{
		return false;
	}
	m_Dat = elements_.back();			elements_.pop_back();		
	proc.mandatory<Begin>();			elements_.pop_back();
	proc.mandatory<LD>();
	m_LD = elements_.back();			elements_.pop_back();		
	proc.mandatory<End>();				elements_.pop_back();

	return true;
}

const bool DAT::saveContent(BinProcessor& proc)
{
	if(m_Dat == nullptr)
		return false;
	proc.mandatory(*m_Dat);
	proc.mandatory<Begin>();
	if(m_LD != nullptr)
		proc.mandatory(*m_LD);
	proc.mandatory<End>();
	return true;
}

int DAT::serialize (std::wostream & _stream)
{
	Dat		*dat	= dynamic_cast<Dat*>(m_Dat.get());
	LD		*ld		= dynamic_cast<LD *>(m_LD.get());
	if (!dat) return 0;

	CP_XML_WRITER(_stream)
	{
		CP_XML_NODE(L"c:dTable")
		{
			CP_XML_NODE(L"c:showHorzBorder")	{ CP_XML_ATTR(L"val", dat->fHasBordHorz ? 1 : 0); }
			CP_XML_NODE(L"c:showVertBorder")	{ CP_XML_ATTR(L"val", dat->fHasBordVert ? 1 : 0); }
			CP_XML_NODE(L"c:showOutline")		{ CP_XML_ATTR(L"val", dat->fHasBordOutline ? 1 : 0); }
			CP_XML_NODE(L"c:showKeys")			{ CP_XML_ATTR(L"val", dat->fShowSeriesKey ? 1 : 0); }

			if (ld && ld->m_FRAME)
				ld->m_FRAME->serialize(CP_XML_STREAM());

			if (ATTACHEDLABEL* label = ld ? dynamic_cast<ATTACHEDLABEL*>(ld->m_ATTACHEDLABEL.get()) : NULL)
				label->serialize_txPr(CP_XML_STREAM(), ld->m_TEXTPROPS);
		}
	}
	return 0;
}
} // namespace XLS

