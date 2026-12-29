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

#include "SERIESFORMAT.h"
#include "AI.h"
#include "SS.h"
#include "ATTACHEDLABEL.h"
#include "TEXTPROPS.h"
#include "CHARTFOMATS.h"

#include "../Biff_records/Series.h"
#include "../Biff_records/Begin.h"
#include "../Biff_records/SerToCrt.h"
#include "../Biff_records/SerParent.h"
#include "../Biff_records/SerAuxTrend.h"
#include "../Biff_records/SerAuxErrBar.h"
#include "../Biff_records/LegendException.h"
#include "../Biff_records/End.h"
#include "../Biff_records/SerAuxTrend.h"
#include "../Biff_records/SerAuxErrBar.h"
#include "../Biff_records/AttachedLabel.h"
#include "../Biff_records/BRAI.h"

namespace XLS
{

SERIESFORMAT::SERIESFORMAT()
{
}

SERIESFORMAT::~SERIESFORMAT()
{
}

//  (SerToCrt / (SerParent (SerAuxTrend / SerAuxErrBar))) 
class Parenthesis_SERIESFORMAT_1: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_SERIESFORMAT_1)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_SERIESFORMAT_1(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if(!proc.optional<SerToCrt>())
		{
			proc.mandatory<SerParent>();
			if(!proc.optional<SerAuxTrend>())
			{
				proc.mandatory<SerAuxErrBar>();
			}
		}
		return true;
	};
};


// (LegendException [Begin ATTACHEDLABEL [TEXTPROPS] End])
class Parenthesis_SERIESFORMAT_2: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_SERIESFORMAT_2)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_SERIESFORMAT_2(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if(!proc.mandatory<LegendException>())
		{
			return false;
		}
		if(proc.optional<Begin>())
		{
			proc.mandatory<ATTACHEDLABEL>();
			proc.optional<TEXTPROPS>();
			proc.mandatory<End>();
		}
		return true;
	};
};


BaseObjectPtr SERIESFORMAT::clone()
{
	return BaseObjectPtr(new SERIESFORMAT(*this));
}


/*
SERIESFORMAT = Series Begin 4AI *SS (SerToCrt / (SerParent (SerAuxTrend / SerAuxErrBar))) 
				*(LegendException [Begin ATTACHEDLABEL [TEXTPROPS] End]) End
*/
const bool SERIESFORMAT::loadContent(BinProcessor& proc)
{
	int count = 0;

	if(!proc.mandatory<Series>())
	{
		return false;
	}
	m_Series = elements_.back();
	elements_.pop_back();
	
	if (proc.getGlobalWorkbookInfo()->Version < 0x0600)	
	{
		if (proc.optional<Begin>()) elements_.pop_back(); //skip
	}
	else
	{
		if (proc.mandatory<Begin>()) elements_.pop_back(); //skip
	}
	
	count = proc.repeated<AI>(4, 4);
	while(count > 0 && elements_.size() > 0)
	{
		m_arAI.insert(m_arAI.begin(), elements_.back());
		elements_.pop_back();
		count--;
	}

	if (proc.mandatory<SS>())
	{
		m_SS = elements_.back();
		elements_.pop_back();
	}	
	//SS* ss_common = dynamic_cast<SS*>(m_SS.get());
	count = proc.repeated<SS>(0, 0);
	while(count > 0)
	{
		//SS* ss = dynamic_cast<SS*>(elements_.back().get());
		//if (ss && ss_common)
		//{
		//	if (!ss->m_LineFormat && ss_common->m_LineFormat)
		//	{
		//		ss->m_LineFormat	= ss_common->m_LineFormat;
		//		ss->m_AreaFormat	= ss_common->m_AreaFormat;
		//		ss->m_PieFormat		= ss_common->m_PieFormat;
		//	}
		//}

		m_arPtSS.insert(m_arPtSS.begin(), elements_.back());
		elements_.pop_back();
		count--;
	}
	//additional series
	if (proc.mandatory<Parenthesis_SERIESFORMAT_1>())
	{
		count = elements_.size();
		while(count > 0)
		{
			if ("SerParent"	== elements_.front()->getClassName())
				m_SerParent = elements_.front();
			else if ("SerToCrt"		== elements_.front()->getClassName())
				m_SerToCrt = elements_.front();
			else if ("SerAuxTrend"	== elements_.front()->getClassName() ||
					 "SerAuxErrBar"	== elements_.front()->getClassName())
			{
				SerParent *parent = dynamic_cast<SerParent*>(m_SerParent.get());
				if (parent  && "SerAuxTrend"	== elements_.front()->getClassName())
				{
					parent->m_SerAuxTrend = elements_.front();
				}
				if (parent  && "SerAuxErrBar"	== elements_.front()->getClassName())
				{
					parent->m_SerAuxErrBar = elements_.front();
				}
			}
			elements_.pop_front();	count--;
		}
	}

	count = proc.repeated<Parenthesis_SERIESFORMAT_2>(0, 0); // it's like "normal"

	count = elements_.size();
	while(count > 0)
	{
		_series_ex ex;

		ex.legendException = elements_.front();
		elements_.pop_front(); count--;

		while ( count > 0 ) 
		{
			if ("ATTACHEDLABEL" == elements_.front()->getClassName())
			{
				ex.attachedLABEL = elements_.front();
			}
			else if ("TEXTPROPS" == elements_.front()->getClassName())
			{
				ex.textPROPS = elements_.front();
			}
			else if ("LegendException" == elements_.front()->getClassName())
			{
				break;	//next
			}
			elements_.pop_front(); count--;
		}
		m_SeriesEx.push_back(ex);
	}

	if (proc.getGlobalWorkbookInfo()->Version < 0x0600)	
	{
		if (proc.optional<End>()) elements_.pop_back(); //skip
	}
	else
	{
		if (proc.mandatory<End>()) elements_.pop_back(); //skip
	}

	return true;
}

const bool SERIESFORMAT::saveContent(BinProcessor& proc)
{
	if(m_Series == nullptr)
		return false;
	proc.mandatory(*m_Series);
	proc.mandatory<Begin>();
	for(auto i : m_arAI)
		if(i != nullptr)
			proc.mandatory(*i);
	for(auto i : m_arPtSS)
		if(i != nullptr)
			proc.mandatory(*i);
	if(m_SerToCrt != nullptr)
		proc.mandatory(*m_SerToCrt);
	if(m_SerParent != nullptr)
	{
		proc.mandatory(*m_SerParent);
		auto castedParent = static_cast<SerParent*>(m_SerParent.get());
		if(castedParent->m_SerAuxTrend != nullptr)
			proc.mandatory(*castedParent->m_SerAuxTrend);
		else if(castedParent->m_SerAuxErrBar != nullptr)
			proc.mandatory(*castedParent->m_SerAuxErrBar);
	}
	for(auto i : m_SeriesEx)
	{
		if(i.legendException == nullptr)
			continue;
		proc.mandatory(*i.legendException);
		if(i.attachedLABEL != nullptr)
		{
			proc.mandatory<Begin>();
			proc.mandatory(*i.attachedLABEL);
			proc.mandatory<End>();
		}
	}
	proc.mandatory<End>();
	return true;
}

int SERIESFORMAT::serialize_legend(std::wostream & _stream, int idx)
{
	for (const _series_ex& entry : m_SeriesEx)
	{
		ATTACHEDLABEL	*att				= dynamic_cast<ATTACHEDLABEL*>	(entry.attachedLABEL.get());
		LegendException *legendException	= dynamic_cast<LegendException*>(entry.legendException.get());

		if (!legendException) continue;

		CP_XML_WRITER(_stream)
		{
			CP_XML_NODE(L"c:legendEntry")
			{
				CP_XML_NODE(L"c:idx")
				{
					// 0xffff is the entry of the series, others are of its points
					CP_XML_ATTR(L"val", legendException->iss == 0xffff ? idx : (int)legendException->iss);
				}
				if (legendException->fDelete)
					legendException->serialize(CP_XML_STREAM());
				else if (att)
					att->serialize_txPr(CP_XML_STREAM(), entry.textPROPS);
			}
		}
	}
	return 0;
}

} // namespace XLS

