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

#include "AXES.h"
#include "../Biff_records/Text.h"
#include "IVAXIS.h"
#include "DVAXIS.h"
#include "SERIESAXIS.h"
#include "ATTACHEDLABEL.h"
#include "FRAME.h"
#include "AXS.h"

#include "../Biff_records/PlotArea.h"
#include "../Biff_records/CatSerRange.h"
#include "../Biff_records/ValueRange.h"
#include "../Biff_records/Axis.h"
#include "../Biff_records/AxcExt.h"

#include <cmath>



namespace XLS
{


AXES::AXES()
{
	bAxisCategories = false;
}


AXES::~AXES()
{
}


//  (DVAXIS DVAXIS)
class Parenthesis_AXES_3: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_AXES_3)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_AXES_3(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if(!proc.mandatory<DVAXIS>())
		{
			return false;
		}
		proc.mandatory<DVAXIS>();
		return true;
	};
};



// (IVAXIS DVAXIS [SERIESAXIS])
class Parenthesis_AXES_2: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_AXES_2)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_AXES_2(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if(!proc.mandatory<IVAXIS>())
		{
			return false;
		}

		proc.mandatory<DVAXIS>();
		proc.optional<SERIESAXIS>();
		return true;
	};
};



//  [IVAXIS DVAXIS [SERIESAXIS] / DVAXIS DVAXIS]
// this is equal to [(IVAXIS DVAXIS [SERIESAXIS]) / (DVAXIS DVAXIS)]
class Parenthesis_AXES_1: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_AXES_1)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_AXES_1(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		return	proc.optional<Parenthesis_AXES_2>() ||
				proc.optional<Parenthesis_AXES_3>();
	};
};



BaseObjectPtr AXES::clone()
{
	return BaseObjectPtr(new AXES(*this));
}


// AXES = [IVAXIS DVAXIS [SERIESAXIS] / DVAXIS DVAXIS] *3ATTACHEDLABEL [PlotArea FRAME]
const bool AXES::loadContent(BinProcessor& proc)
{
	bool res = false;
	if (proc.optional<Parenthesis_AXES_1>())
	{
		int count = elements_.size();

		while(count > 0)
		{
			IVAXIS		* iv	= dynamic_cast<IVAXIS*>		(elements_.front().get());
			DVAXIS		* dv	= dynamic_cast<DVAXIS*>		(elements_.front().get());
			SERIESAXIS	* ser	= dynamic_cast<SERIESAXIS*>	(elements_.front().get());

			int id		= -1;
			int type	= -1;

			Axis * axis = NULL;
			AXS * axs	= NULL;

			if (iv) 
			{	
				bAxisCategories = true;

				id		= iv->id;
				type	= 1;

				axis = dynamic_cast<Axis *>(iv->m_Axis.get());
				axs	= dynamic_cast<AXS *>(iv->m_AXS.get());
				if (axs)	axs->m_bCategories = true;
			}
			if (dv)
			{
				id		= dv->id;
				type	= 2;
				
				axis = dynamic_cast<Axis *>(dv->m_Axis.get());
				axs	= dynamic_cast<AXS *>(dv->m_AXS.get());
				
			}
			if (ser)
			{
				id		= ser->id;
				type	= 3;
			}
			if ((axis) && (axis->wType == (_UINT16)0) && axs)
			{
				if (!m_Wall)	m_Wall = iv ? iv->m_AXS : dv->m_AXS;
			}
			if ((axis) && (axis->wType == (_UINT16)1) && axs)
			{
				if (!m_Floor)	m_Floor = iv ? iv->m_AXS : dv->m_AXS;
			}

			if (id > 0)
			{
				m_arAxesId.push_back(std::pair<int, int>(id, type));
				m_arAxes.push_back(elements_.front());
			}
			elements_.pop_front();
			count--;
		}
		res = true;
	}

	int count = proc.repeated<ATTACHEDLABEL>(0, 3);
	while(count > 0)
	{
		m_arATTACHEDLABEL.insert(m_arATTACHEDLABEL.begin(), elements_.back());
		elements_.pop_back();
		count--;
	}

	if(proc.optional<PlotArea>())
	{
		elements_.pop_back(); //no data
	
		if (proc.mandatory<FRAME>())
		{	
			m_PlotArea_FRAME = elements_.back();
			elements_.pop_back();
			res = true; // a pie has no axes
		}
	}

	return res;
}

const bool AXES::saveContent(BinProcessor& proc)
{
	for(auto i: m_arAxes)
		if(i != nullptr)
			proc.mandatory(*i);
	for(auto i: m_arATTACHEDLABEL)
		if(i!= nullptr)
			proc.mandatory(*i);
	if(m_PlotArea_FRAME != nullptr)
	{
		proc.mandatory<PlotArea>();
		proc.mandatory(*m_PlotArea_FRAME);
	}
	return true;
}

int AXES::serialize(std::wostream & _stream)
{
	return serialize(_stream, false);
}

// An axis says in .xls where the other one crosses it, and in .xlsx where it crosses the other one
void AXES::serialize_crosses(std::wostream & _stream, BaseObject* crossed)
{
	IVAXIS		*iv			= dynamic_cast<IVAXIS*>(crossed);
	DVAXIS		*dv			= dynamic_cast<DVAXIS*>(crossed);
	CatSerRange	*categories	= iv ? dynamic_cast<CatSerRange*>(iv->m_CatSerRange.get()) : NULL;
	AxcExt		*dates		= iv && iv->bDataAxis ? dynamic_cast<AxcExt*>(iv->m_AxcExt.get()) : NULL;
	ValueRange	*values		= dv ? dynamic_cast<ValueRange*>(dv->m_ValueRange.get()) : NULL;

	bool	bMax	= (categories && categories->fMaxCross) || (values && values->fMaxCross);
	bool	bAt		= false;
	double	dAt		= 0;

	if (dates)
	{
		bAt	= !dates->fAutoCross;
		dAt	= dates->catCrossDate;
	}
	else if (categories)
	{
		bAt	= categories->catCross > 1;
		dAt	= categories->catCross;
	}
	else if (values)
	{
		bAt	= !values->fAutoCross;
		dAt	= values->fLog ? pow(10, values->numCross.data.value) : values->numCross.data.value;
	}

	CP_XML_WRITER(_stream)
	{
		if (!bMax && bAt)
		{
			CP_XML_NODE(L"c:crossesAt")	{ CP_XML_ATTR(L"val", dAt); }
		}
		else
		{
			CP_XML_NODE(L"c:crosses")	{ CP_XML_ATTR(L"val", bMax ? L"max" : L"autoZero"); }
		}
	}
}

// The side of the plot area an axis is on follows from where it crosses the other one
std::wstring AXES::get_position(size_t index)
{
	const auto type = [this](size_t i)
	{
		IVAXIS*	iv = dynamic_cast<IVAXIS*>(m_arAxes[i].get());
		DVAXIS*	dv = dynamic_cast<DVAXIS*>(m_arAxes[i].get());
		Axis*	axis = dynamic_cast<Axis*>(iv ? iv->m_Axis.get() : (dv ? dv->m_Axis.get() : NULL));
		return axis ? (int)axis->wType : -1;
	};
	const int own = type(index);
	if (own != 0 && own != 1) return L"b";

	bool far_side = false;
	for (size_t i = 0; i < m_arAxes.size(); i++)
	{
		if (type(i) != 1 - own) continue;

		IVAXIS*			iv			= dynamic_cast<IVAXIS*>(m_arAxes[i].get());
		DVAXIS*			dv			= dynamic_cast<DVAXIS*>(m_arAxes[i].get());
		CatSerRange*	categories	= iv ? dynamic_cast<CatSerRange*>(iv->m_CatSerRange.get()) : NULL;
		ValueRange*		values		= dv ? dynamic_cast<ValueRange*>(dv->m_ValueRange.get()) : NULL;

		const bool at_max	= (categories && categories->fMaxCross) || (values && values->fMaxCross);
		const bool reversed	= (categories && categories->fReversed) || (values && values->fReversed);
		far_side = at_max != reversed;
	}
	const bool horizontal = (own == 0) != m_bTranspose;

	if (horizontal)	return far_side ? L"t" : L"b";
	return far_side ? L"r" : L"l";
}

int AXES::serialize(std::wostream & _stream, bool secondary)
{
	CatSerRange * iv_CatSerRange = NULL;

	for (size_t i = 0 ; i < m_arAxes.size(); i++)
	{
		IVAXIS * iv = dynamic_cast<IVAXIS*>	(m_arAxes[i].get());
		if (iv)
		{
			iv_CatSerRange = dynamic_cast<CatSerRange*>	(iv->m_CatSerRange.get());			
			break;
		}

	}	
	CP_XML_WRITER(_stream)    
	{
		for (size_t i = 0 ; i < m_arAxes.size(); i++)
		{
			if (!m_arAxes[i])
				continue;

			IVAXIS		* iv	= dynamic_cast<IVAXIS*>		(m_arAxes[i].get());
			DVAXIS		* dv	= dynamic_cast<DVAXIS*>		(m_arAxes[i].get());
			SERIESAXIS	* ser	= dynamic_cast<SERIESAXIS*>	(m_arAxes[i].get());

			std::wstring node_ax_type = L"c:valAx";
			if (iv)
			{
				if (iv->bDataAxis)	node_ax_type = L"c:dateAx";
				else				node_ax_type = L"c:catAx";

				iv->m_bSecondary = secondary;
			}
			if (ser) 
			{
				node_ax_type = L"c:serAx";
				ser->m_bSecondary = secondary;
			}
			if (dv) 
			{
				dv->m_bSecondary = secondary;
			}
			CP_XML_NODE(node_ax_type)
			{
				Axis* axis = dynamic_cast<Axis*>(iv ? iv->m_Axis.get() : (dv ? dv->m_Axis.get() : NULL));

				// what the title of the axis is linked to
				const short link = ser ? 7 : ((axis && axis->wType == (_UINT16)1) ? 2 : 3);

				ATTACHEDLABEL	*label = NULL;
				for (const BaseObjectPtr& item : m_arATTACHEDLABEL)
				{
					ATTACHEDLABEL	*l_= dynamic_cast<ATTACHEDLABEL *>(item.get());
					Text			*text = l_ ? dynamic_cast<Text*>(l_->m_TextProperties.get()) : NULL;

					if (l_ && l_->m_iLinkObject == link && l_->m_bUsed == false && !(text && text->fDeleted))
					{
						label = l_;
						l_->m_bUsed = true;
						break;
					}
				}
				if (iv)		iv->m_sPosition		= get_position(i);
				if (dv)		dv->m_sPosition		= get_position(i);
				if (ser)	ser->m_sPosition	= L"b";

				if (AXS* axs = dynamic_cast<AXS*>(iv ? iv->m_AXS.get() : (dv ? dv->m_AXS.get() : ser ? ser->m_AXS.get() : NULL)))
				{
					axs->m_bRadar		= m_bRadar;
					axs->m_bRadarLabels	= m_bRadarLabels;
					axs->m_nDataFormat	= link == 2 ? m_nValueFormat : (link == 3 ? m_nCategoryFormat : 0);
				}

				m_arAxes[i]->serialize(CP_XML_STREAM());
				
				if (label)
				{
					CP_XML_NODE(L"c:title")
					{
						label->serialize(CP_XML_STREAM());
					}
				}	
				for (size_t j = 0 ; j < m_arAxesId.size(); j++)
				{
					if (m_arAxesId[j].first != m_arAxesId[i].first && m_arAxesId[j].second != 3)
					{
						if (m_arAxesId[i].second == 3 && m_arAxesId[j].second == 1)continue;

						CP_XML_NODE(L"c:crossAx") {CP_XML_ATTR(L"val", m_arAxesId[j].first);}

						if (!ser && j < m_arAxes.size())
							serialize_crosses(CP_XML_STREAM(), m_arAxes[j].get());
					}
				}
				if (dv)
				{
					CP_XML_NODE(L"c:crossBetween")
					{
						if ((iv_CatSerRange == NULL) || (iv_CatSerRange->fBetween == false))
						{
							CP_XML_ATTR(L"val", L"midCat"); 
						}
						else
						{
							CP_XML_ATTR(L"val", L"between"); 
						}
					}
				}
			}
		}
	}
	return 0;
}
} // namespace XLS

