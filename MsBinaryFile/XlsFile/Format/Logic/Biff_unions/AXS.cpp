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

#include "AXS.h"
#include "GELFRAME.h"
#include "SHAPEPROPS.h"
#include "TEXTPROPS.h"
#include "ChartStreams.h"
#include "../Biff_records/IFmtRecord.h"
#include "../Biff_records/Tick.h"
#include "../Biff_records/FontX.h"
#include "../Biff_records/AxisLine.h"
#include "../Biff_records/LineFormat.h"
#include "../Biff_records/AreaFormat.h"
#include "../Biff_records/TextPropsStream.h"
#include "../Biff_records/ContinueFrt12.h"
#include "../Biff_records/Font.h"
#include "../Biff_records/StartObject.h"
#include "../Biff_records/EndObject.h"
namespace XLS
{


AXS::AXS()
{
}


AXS::~AXS()
{
}


//  (AxisLine LineFormat)
class Parenthesis_AXS_1: public ABNFParenthesis
{
	BASE_OBJECT_DEFINE_CLASS_NAME(Parenthesis_AXS_1)
public:
	BaseObjectPtr clone()
	{
		return BaseObjectPtr(new Parenthesis_AXS_1(*this));
	}

	const bool loadContent(BinProcessor& proc)
	{
		if(!proc.mandatory<AxisLine>())
		{
			return false;
		}
		proc.mandatory<LineFormat>();

		if (proc.optional<StartObject>())
		{
			proc.optional<EndObject>();
		}
		return true;
	};
};



BaseObjectPtr AXS::clone()
{
	return BaseObjectPtr(new AXS(*this));
}


/*
AXS = [IFmtRecord] [Tick] [FontX] *4(AxisLine LineFormat) [AreaFormat] [GELFRAME] *4SHAPEPROPS 
		[TextPropsStream *ContinueFrt12]
*/
const bool AXS::loadContent(BinProcessor& proc)
{
	pGlobalWorkbookInfoPtr = proc.getGlobalWorkbookInfo();

	int count = 0;

	if (proc.optional<IFmtRecord>())
	{
		m_IFmtRecord = elements_.back();
		elements_.pop_back();
	}
	
	if (proc.optional<Tick>())
	{
		m_Tick = elements_.back();
		elements_.pop_back();
	}

	if (proc.optional<FontX>())
	{
		m_FontX = elements_.back();
		elements_.pop_back();
	}
	
	count = proc.repeated<Parenthesis_AXS_1>(0, 4);
	while(count > 0)
	{
		_axis_line_format a;
		a.axisLine		= elements_.front();		elements_.pop_front();
		a.lineFormat	= elements_.front();		elements_.pop_front();
		
		m_AxisLine_Format.push_back( a);
		count--;
	}

	if (proc.optional<AreaFormat>())
	{
		m_AreaFormat = elements_.back();
		elements_.pop_back();
	}
	
	if (proc.optional<GELFRAME>())
	{
		m_GELFRAME = elements_.back();
		elements_.pop_back();
	}
	
	for (count = proc.repeated<SHAPEPROPS>(0, 4); count > 0; --count)
	{
		m_arSHAPEPROPS.push_back(elements_.back());
		elements_.pop_back();
	}

	if (proc.optional<TEXTPROPS>())
	{
		m_TEXTPROPS = elements_.back();
		elements_.pop_back();
	}
	
	return true;
}

const bool AXS::saveContent(BinProcessor& proc)
{
	if(m_IFmtRecord != nullptr)
		proc.mandatory(*m_IFmtRecord);
	if(m_Tick != nullptr)
		proc.mandatory(*m_Tick);
	if(m_FontX != nullptr)
		proc.mandatory(*m_FontX);
	for(auto i : m_AxisLine_Format)
	{
		if(i.axisLine != nullptr)
			proc.mandatory(*i.axisLine);
		if(i.lineFormat != nullptr)
			proc.mandatory(*i.lineFormat);
	}
	if(m_AreaFormat != nullptr)
		proc.mandatory(*m_AreaFormat);
	if(m_GELFRAME != nullptr)
		proc.optional(*m_GELFRAME);
	return true;
}

int AXS::serialize(std::wostream & _stream)
{
	BaseObjectPtr axis_line_format;
	bool has_major_grid = false;
	Tick * tick = dynamic_cast<Tick*>(m_Tick.get());

	CP_XML_WRITER(_stream)    
	{
		for (size_t i = 0 ; i < m_AxisLine_Format.size(); i++)
		{
			std::wstring grid;
			
			AxisLine *axis_line = dynamic_cast<AxisLine*>(m_AxisLine_Format[i].axisLine.get());
			if (axis_line)
			{
				if (axis_line->id == (_UINT16)0) axis_line_format = m_AxisLine_Format[i].lineFormat;
				if (axis_line->id == (_UINT16)1) grid = L"c:majorGridlines";
				if (axis_line->id == (_UINT16)2) grid = L"c:minorGridlines";
				if (axis_line->id == (_UINT16)3) {}//wall || floor TODO
			}
			
			if (axis_line && axis_line->id == (_UINT16)1) has_major_grid = true;

			if (!grid.empty() && m_AxisLine_Format[i].lineFormat)
			{
				CP_XML_NODE(grid)
				{
					if (!ChartStreams::WriteShape(CP_XML_STREAM(), m_arSHAPEPROPS, axis_line->id, ChartStreams::LineData(m_AxisLine_Format[i].lineFormat)))
					{
						CP_XML_NODE(L"c:spPr")
						{
							m_AxisLine_Format[i].lineFormat->serialize(CP_XML_STREAM());
						}
					}
				}
			}
				
		}

		if (m_bRadar && m_bCategories && !has_major_grid && has_line())
		{
			// the lines from the center, which are always there and look like the axis
			CP_XML_NODE(L"c:majorGridlines")
			{
				serialize_line(CP_XML_STREAM(), axis_line_format);
			}
		}
		IFmtRecord* format = dynamic_cast<IFmtRecord*>(m_IFmtRecord.get());
		if (pGlobalWorkbookInfoPtr)
		{
			CP_XML_NODE(L"c:numFmt")
			{
				CP_XML_ATTR(L"formatCode", pGlobalWorkbookInfoPtr->GetNumFormat(format ? format->ifmt : m_nDataFormat));
				CP_XML_ATTR(L"sourceLinked", format ? 0 : 1);
			}
		}
		if (tick)
		{
			const unsigned char position = tick->tlt;
			if (m_bRadar && m_bCategories && !m_bRadarLabels)
				tick->tlt = 0;
			tick->serialize(_stream);
			tick->tlt = position;
		}
		else
		{
			CP_XML_NODE(L"c:majorTickMark") { CP_XML_ATTR(L"val", L"out"); }
			CP_XML_NODE(L"c:minorTickMark") { CP_XML_ATTR(L"val", L"none"); }
			CP_XML_NODE(L"c:tickLblPos")	{ CP_XML_ATTR(L"val", L"nextTo"); }
		}
		if (has_line() && !(m_bRadar && m_bCategories))
		{
			serialize_line(_stream, axis_line_format);
		}
		FontX* font_index = dynamic_cast<FontX*>(m_FontX.get());
		const BaseObjectPtr text_font = pGlobalWorkbookInfoPtr ? pGlobalWorkbookInfoPtr->GetFont(font_index ? (_UINT16)font_index->iFont : 0) : BaseObjectPtr();

		if (!ChartStreams::WriteText(_stream, m_TEXTPROPS, ChartStreams::TickData(m_Tick, text_font, m_bCategories)) &&
			((m_FontX) || ((tick) && (!tick->fAutoRot))))
		{
			CP_XML_NODE(L"c:txPr")
			{
				bool rtl = false;
				CP_XML_NODE(L"a:bodyPr")
				{
					if (tick)
					{
						if (tick->fAutoRot == false)
						{
							if (tick->trot == (_UINT16)0xffff)	CP_XML_ATTR(L"vert", L"vert");
							else if (tick->trot == (_UINT16)0xff)
							{
								CP_XML_ATTR(L"rot", 0);
								CP_XML_ATTR(L"vert", L"wordArtVert");
							}
							else
							{
								if (tick->trot > 90)	
								{
									CP_XML_ATTR(L"rot", (tick->trot - 90)	* 60000);	
									switch(tick->rot)
									{
										case 0: CP_XML_ATTR(L"vert", L"horz");			break;
										case 1: CP_XML_ATTR(L"vert", L"wordArtVert");	break;
										case 2: CP_XML_ATTR(L"vert", L"vert270");		break;
										case 3: CP_XML_ATTR(L"vert", L"vert");			break;
									}	
								}
								else
								{
									CP_XML_ATTR(L"rot",	-tick->trot			* 60000);
									CP_XML_ATTR(L"vert", L"horz");		//(1-333.xls) .. TODO maybe here check the horizontal axis or not
								}
								

							}
						}
						if (tick->iReadingOrder == (unsigned char)2) rtl = true;
					}
				}
			
				CP_XML_NODE(L"a:p")
				{
					CP_XML_NODE(L"a:pPr")
					{
						if (rtl)
						{
							CP_XML_ATTR(L"rtl", 1);
						}
						FontX * font = dynamic_cast<FontX*>(m_FontX.get());
						
						_CP_OPT(_UINT32) color;
						if (tick) color = ( tick->rgb.red << 16) + (tick->rgb.green << 8) + tick->rgb.blue;
						
                        int iFont = font ? (_UINT16)font->iFont : -1;

						serialize_rPr (CP_XML_STREAM(), iFont, color, rtl, true);
					}
					CP_XML_NODE(L"a:endParaRPr");
				}
			}
		}
	}
	return 0;
}

void AXS::serialize_line(std::wostream & _stream, BaseObjectPtr line)
{
	if (ChartStreams::WriteShape(_stream, m_arSHAPEPROPS, 0, ChartStreams::LineData(line)) || !line)
		return;

	CP_XML_WRITER(_stream)
	{
		CP_XML_NODE(L"c:spPr")
		{
			line->serialize(CP_XML_STREAM());
		}
	}
}

bool AXS::is_deleted() const
{
	return !(m_bRadar && m_bCategories) && !has_line();
}

bool AXS::has_line() const
{
	for (const _axis_line_format& format : m_AxisLine_Format)
	{
		AxisLine*	axis_line	= dynamic_cast<AxisLine*>(format.axisLine.get());
		LineFormat*	line		= dynamic_cast<LineFormat*>(format.lineFormat.get());

		if (axis_line && line && axis_line->id == (_UINT16)0)
			return line->fAxisOn;
	}
	return true;
}

int AXS::serialize_wall(std::wostream & _stream)
{
	BaseObjectPtr line;
	for (const _axis_line_format& format : m_AxisLine_Format)
	{
		AxisLine* axis_line = dynamic_cast<AxisLine*>(format.axisLine.get());
		if (axis_line && axis_line->id == (_UINT16)3)
			line = format.lineFormat;
	}
	if (ChartStreams::WriteShape(_stream, m_arSHAPEPROPS, 3, ChartStreams::LineData(line) + ChartStreams::AreaData(m_AreaFormat, m_GELFRAME)))
		return 1;

	if (!m_AreaFormat && !m_GELFRAME && !line) return 0;

	CP_XML_WRITER(_stream)
	{
		CP_XML_NODE(L"c:spPr")
		{
			if (m_GELFRAME)			m_GELFRAME->serialize(CP_XML_STREAM());
			else if (m_AreaFormat)	m_AreaFormat->serialize(CP_XML_STREAM());

			if (line)				line->serialize(CP_XML_STREAM());
		}
	}
	return 0;
}

int AXS::serialize_rPr (std::wostream & _stream, int iFmt, _CP_OPT(unsigned int) color, bool rtl, bool defRPr)
{
	if (!pGlobalWorkbookInfoPtr) return 0;

	Font * font = dynamic_cast<Font*>(pGlobalWorkbookInfoPtr->GetFont(iFmt).get());

	if (font)
	{
		FillInfoExt cFont;
		if (color)
		{
			cFont = font->color_ext;
			font->color_ext.enabled = true;
			font->color_ext.xclrValue = *color;
			font->color_ext.xclrType = 2; //rgb
		}
		font->serialize_rPr(_stream, rtl, defRPr);

		if (color)font->color_ext = cFont;
	}
	else if (color)
	{
		CP_XML_WRITER(_stream)    
		{
			CP_XML_NODE(L"a:defRPr")
			{
				CP_XML_NODE(L"a:solidFill")
				{
					CP_XML_NODE(L"a:srgbClr")
					{
						CP_XML_ATTR(L"val", STR::toRGB(*color)); 
					}				
				}
			}
		}
	}
	
	return 0;
}
} // namespace XLS

