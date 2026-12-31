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

#include "DVAXIS.h"
#include "../Biff_records/Text.h"
#include "ATTACHEDLABEL.h"
#include "../Biff_records/YMult.h"
#include "AXM.h"
#include "AXS.h"
#include "CRTMLFRT.h"

#include "../Biff_records/Axis.h"
#include "../Biff_records/Begin.h"
#include "../Biff_records/ValueRange.h"
#include "../Biff_records/End.h"
#include "../Biff_records/CatSerRange.h"
#include "../Biff_records/Tick.h"
#include "../Biff_records/FontX.h"
#include "../Biff_records/AxisLine.h"
#include "../Biff_records/LineFormat.h"

namespace XLS
{


DVAXIS::DVAXIS() :	id(0)
{
	m_bSecondary = false;
}


DVAXIS::~DVAXIS()
{
}


BaseObjectPtr DVAXIS::clone()
{
	return BaseObjectPtr(new DVAXIS(*this));
}


const bool DVAXIS::loadContentRead(BinReaderProcessor& proc)
{
	bool ok = loadContent(proc);
	if(ok)
	{
		id = proc.getGlobalWorkbookInfo()->last_Axes_id++;
	}
	return ok;
}

// DVAXIS = Axis Begin [ValueRange] [AXM] AXS [CRTMLFRT] End
const bool DVAXIS::loadContent(BinProcessor& proc)
{
	if(!proc.mandatory<Axis>())
	{
		return false;
	}
	m_Axis = elements_.back();
	elements_.pop_back();

	if (!proc.mandatory<Begin>())
	{
		return true;
	}
	elements_.pop_back();
	
	if (proc.optional<ValueRange>())
	{
		m_ValueRange = elements_.back();
		elements_.pop_back();
	}
	
	if (proc.optional<AXM>())
	{
		m_AXM = elements_.back();
		elements_.pop_back();
	}
	
	if (proc.mandatory<AXS>())
	{
		m_AXS = elements_.back();
		elements_.pop_back();
	}

	for (int nCount = proc.repeated<CRTMLFRT>(0, 0); nCount > 0; --nCount)
	{
		m_arCRTMLFRT.insert(m_arCRTMLFRT.begin(), elements_.back());
		elements_.pop_back();
	}
	
	if (proc.mandatory<End>())					elements_.pop_back();

	return true;
}

const bool DVAXIS::saveContent(BinProcessor& proc)
{
	if(m_Axis == nullptr)
		return false;
	proc.mandatory(*m_Axis);
	proc.mandatory<Begin>();
	if(m_ValueRange != nullptr)
		proc.mandatory(*m_ValueRange);
	if(m_AXM != nullptr)
		proc.mandatory(*m_AXM);
	if(m_AXS != nullptr)
		proc.mandatory(*m_AXS);
	proc.mandatory<End>();
	return true;
}

int DVAXIS::serialize(std::wostream & _stream)
{
	ValueRange	*value_range	= dynamic_cast<ValueRange*>	(m_ValueRange.get());
	Axis		*axis			= dynamic_cast<Axis*>		(m_Axis.get());
	AXS			*axs			= dynamic_cast<AXS*>		(m_AXS.get());

	
	int axes_type = axis ? axis->wType + 1 : 1;

	double	log_base	= 10; // the records only have powers of 10; other bases have their own settings
	bool	own_base	= CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingLogBase, log_base) && log_base > 0;
	bool	logarithmic	= value_range && value_range->fLog;

	const auto get_value = [&](double record, CRTMLFRT::Setting setting)
	{
		double value = 0;
		if (logarithmic && own_base && CRTMLFRT::GetNumber(m_arCRTMLFRT, setting, value))
			return value;
		return logarithmic ? pow(10, record) : record;
	};

	CP_XML_WRITER(_stream)    
	{
		CP_XML_NODE(L"c:axId")
		{
			CP_XML_ATTR(L"val", id);
		}
		CP_XML_NODE(L"c:scaling")
		{
			CP_XML_NODE(L"c:orientation")
			{
				if ((value_range) && (value_range->fReversed)) CP_XML_ATTR(L"val", L"maxMin");
				else CP_XML_ATTR(L"val", L"minMax"); 
			}
			if (logarithmic)
			{
				CP_XML_NODE(L"c:logBase") {  CP_XML_ATTR(L"val", STR::double2short(log_base)); }
			}
			if (value_range && value_range->fAutoMax == false)
			{
				CP_XML_NODE(L"c:max") { CP_XML_ATTR(L"val", STR::double2short(get_value(value_range->numMax.data.value, CRTMLFRT::settingMax))); }
			}
			if (value_range && value_range->fAutoMin == false)
			{
				CP_XML_NODE(L"c:min") { CP_XML_ATTR(L"val", STR::double2short(get_value(value_range->numMin.data.value, CRTMLFRT::settingMin))); }
			}
		}
		CP_XML_NODE(L"c:delete"){  CP_XML_ATTR(L"val", axs && axs->is_deleted() ? 1 : 0); }
//-------------------------------------------------------------------------------
		CP_XML_NODE(L"c:axPos") { CP_XML_ATTR(L"val", m_sPosition); }
//----------------------------------------------------------------------------------------------
		if (m_AXS)
		{
			m_AXS->serialize(_stream);
		}

		if (value_range && value_range->fAutoMajor == false)
		{
			CP_XML_NODE(L"c:majorUnit") { CP_XML_ATTR(L"val", STR::double2short(get_value(value_range->numMajor.data.value, CRTMLFRT::settingMajorUnit))); }
		}
		if (value_range && value_range->fAutoMinor == false)
		{
			CP_XML_NODE(L"c:minorUnit") { CP_XML_ATTR(L"val", STR::double2short(get_value(value_range->numMinor.data.value, CRTMLFRT::settingMinorUnit))); }
		}
		AXM		*units			= dynamic_cast<AXM*>(m_AXM.get());
		YMult	*multiplier		= units ? dynamic_cast<YMult*>(units->m_YMult.get()) : NULL;

		if (multiplier && multiplier->axmid != 0)
		{
			CP_XML_NODE(L"c:dispUnits")
			{
				static const wchar_t* names[] = { L"hundreds", L"thousands", L"tenThousands", L"hundredThousands", L"millions",
					L"tenMillions", L"hundredMillions", L"billions", L"trillions" };

				if (multiplier->axmid > 0 && multiplier->axmid <= 9)
				{
					CP_XML_NODE(L"c:builtInUnit") { CP_XML_ATTR(L"val", names[multiplier->axmid - 1]); }
				}
				else
				{
					CP_XML_NODE(L"c:custUnit") { CP_XML_ATTR(L"val", STR::double2short(multiplier->numLabelMultiplier.data.value)); }
				}
				ATTACHEDLABEL* label = dynamic_cast<ATTACHEDLABEL*>(units->m_ATTACHEDLABEL.get());

				Text* text = label ? dynamic_cast<Text*>(label->m_TextProperties.get()) : NULL;

				if (multiplier->fAutoShowMultiplier && text && !text->fDeleted)
				{
					CP_XML_NODE(L"c:dispUnitsLbl")
					{
						label->serialize(CP_XML_STREAM());
					}
				}
			}
		}
	}
	
	return axes_type;
}

} // namespace XLS

