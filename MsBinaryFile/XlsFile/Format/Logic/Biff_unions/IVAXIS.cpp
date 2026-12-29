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

#include "IVAXIS.h"
#include "AXS.h"
#include "CRTMLFRT.h"
#include "../Biff_records/Axis.h"
#include "../Biff_records/Begin.h"
#include "../Biff_records/CatSerRange.h"
#include "../Biff_records/AxcExt.h"
#include "../Biff_records/CatLab.h"
#include "../Biff_records/End.h"

namespace XLS
{


IVAXIS::IVAXIS()
:	id(0), bDataAxis(false)
{
	m_bSecondary = false;
}


IVAXIS::~IVAXIS()
{
}


BaseObjectPtr IVAXIS::clone()
{
	return BaseObjectPtr(new IVAXIS(*this));
}


const bool IVAXIS::loadContentRead(BinReaderProcessor& proc)
{
	bool ok = loadContent(proc);
	if(ok)
	{
		id = proc.getGlobalWorkbookInfo()->last_Axes_id++;
	}
	return ok;
}

// IVAXIS = Axis Begin [CatSerRange] AxcExt [CatLab] AXS [CRTMLFRT] End
const bool IVAXIS::loadContent(BinProcessor& proc)
{
	// This is the way to distinguish IVAXIS and DVAXIS
	if(!proc.checkNextRecord(rt_AxcExt, 4) && !proc.checkNextRecord(rt_CatSerRange, 4))
	{
		return false;
	}
	if(!proc.mandatory<Axis>())
	{
		return false;
	}
	m_Axis = elements_.back();
	elements_.pop_back();

	proc.mandatory<Begin>();					elements_.pop_back();
	
	if (proc.optional<CatSerRange>())
	{
		m_CatSerRange = elements_.back();
		elements_.pop_back();
	}

	if (proc.optional<AxcExt>()) // 4-th place
	{
		m_AxcExt = elements_.back();
		elements_.pop_back();
		
		AxcExt *ext = dynamic_cast<AxcExt *>(m_AxcExt.get());
		bDataAxis = ext->fDateAxis;
	}

	if (proc.optional<CatLab>())
	{
		m_CatLab = elements_.back();
		elements_.pop_back();
	}
	if (proc.optional<AXS>())
	{
		m_AXS = elements_.back();
		elements_.pop_back();
	}
	for (int nCount = proc.repeated<CRTMLFRT>(0, 0); nCount > 0; --nCount)
	{
		m_arCRTMLFRT.insert(m_arCRTMLFRT.begin(), elements_.back());
		elements_.pop_back();
	}

	if (proc.mandatory<End>())				elements_.pop_back();

	return true;
}

const bool IVAXIS::saveContent(BinProcessor& proc)
{
	if(m_Axis == nullptr)
		return false;
	proc.mandatory(*m_Axis);
	proc.mandatory<Begin>();
	if(m_CatSerRange != nullptr)
		proc.mandatory(*m_CatSerRange);
	if(m_AxcExt != nullptr)
		proc.mandatory(*m_AxcExt);
	if(m_CatLab != nullptr)
		proc.mandatory(*m_CatLab);
	if(m_AXS != nullptr)
		proc.mandatory(*m_AXS);
	proc.mandatory<End>();
	return true;
}

int IVAXIS::serialize(std::wostream & _stream)
{
	CatSerRange * cat_ser_range = dynamic_cast<CatSerRange*>(m_CatSerRange.get());
	Axis		* axis			= dynamic_cast<Axis*>		(m_Axis.get());
	AXS			*axs			= dynamic_cast<AXS*>		(m_AXS.get());
	AxcExt		* axcExt		= dynamic_cast<AxcExt*>		(m_AxcExt.get());

	int axes_type = axis ? axis->wType + 1 : 1;

	CP_XML_WRITER(_stream)    
	{
		CP_XML_NODE(L"c:axId")
		{
			CP_XML_ATTR(L"val", id);
		}
		
		CP_XML_NODE(L"c:scaling")
		{
			if (cat_ser_range && cat_ser_range->fReversed)
			{
				CP_XML_NODE(L"c:orientation"){  CP_XML_ATTR(L"val", L"maxMin"); }
			}else
			{
				CP_XML_NODE(L"c:orientation"){  CP_XML_ATTR(L"val", L"minMax"); }
			}
			if (axcExt)
			{
				axcExt->serialize_scaling(CP_XML_STREAM());

				// The intervals that were chosen automatically are in the records too; only this tells them apart
				double value = 0;
				if (CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingMajorUnit, value) || CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingMajorTimeUnit, value))
					axcExt->fAutoMajor = true;
				if (CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingMinorUnit, value) || CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingMinorTimeUnit, value))
					axcExt->fAutoMinor = true;
				if (CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingBaseTimeUnit, value))
					axcExt->fAutoBase = true;
				if (axs && axs->m_bRadar)
					axcExt->fAutoDate = false;
			}
		}
		CP_XML_NODE(L"c:delete"){  CP_XML_ATTR(L"val", axs && axs->is_deleted() ? 1 : 0); }
		
//-------------------------------------------------------------------------------
		CP_XML_NODE(L"c:axPos") { CP_XML_ATTR(L"val", m_sPosition); }
//-----------------------------------------------------------------------------------
		if (m_AXS)
			m_AXS->serialize(_stream);

		if (m_AxcExt)
			m_AxcExt->serialize(_stream);
	
		if (cat_ser_range && !bDataAxis)
		{
			// In files of Excel 2007 and later the setting says that the interval is the automatic one
			double value = 0;
			const bool modern		= CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingNoMultiLevel, value);
			const bool auto_labels	= CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingLabelInterval, value) || (!modern && cat_ser_range->catLabel <= 1);
			const bool auto_marks	= CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingMarkInterval, value) || (!modern && cat_ser_range->catMark <= 1);

			if (!auto_labels && cat_ser_range->catLabel > 0 && cat_ser_range->catLabel <= 31999)
			{
				CP_XML_NODE(L"c:tickLblSkip") { CP_XML_ATTR(L"val", cat_ser_range->catLabel); }
			}
			if (!auto_marks && cat_ser_range->catMark > 0 && cat_ser_range->catMark <= 31999)
			{
				CP_XML_NODE(L"c:tickMarkSkip") { CP_XML_ATTR(L"val", cat_ser_range->catMark); }
			}
		}
		CatLab* label = dynamic_cast<CatLab*>(m_CatLab.get());

		if (!bDataAxis)
		{
			CP_XML_NODE(L"c:lblAlgn")
			{
				switch(label ? label->at : 2)
				{
				case 0x0001:	CP_XML_ATTR(L"val", L"l");	break;
				case 0x0003:	CP_XML_ATTR(L"val", L"r");	break;
				case 0x0002:
				default:		CP_XML_ATTR(L"val", L"ctr"); break;
				}
			}
			double value = 0;
			CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingNoMultiLevel, value);

			CP_XML_NODE(L"c:noMultiLvlLbl") { CP_XML_ATTR(L"val", value != 0 ? 1 : 0); }
		}
		CP_XML_NODE(L"c:lblOffset")
		{
			CP_XML_ATTR(L"val", label ? label->wOffset : 100);
		}
	}
	
	return 	axes_type;
}
} // namespace XLS

