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

#include "ChartSheetSubstream.h"

#include "Biff_records/WriteProtect.h"
#include "Biff_records/SheetExt.h"
#include "Biff_records/WebPub.h"
#include "Biff_records/HFPicture.h"
#include "Biff_records/PrintSize.h"
#include "Biff_records/Fbi.h"
#include "Biff_records/Fbi2.h"
#include "Biff_records/ClrtClient.h"
#include "Biff_records/Palette.h"
#include "Biff_records/SXViewLink.h"
#include "Biff_records/PivotChartBits.h"
#include "Biff_records/SBaseRef.h"
#include "Biff_records/MsoDrawingGroup.h"
#include "Biff_records/Units.h"
#include "Biff_records/CodeName.h"
#include "Biff_records/EOF.h"
#include "Biff_records/BOF.h"
#include "Biff_records/AreaFormat.h"
#include "Biff_records/SerToCrt.h"
#include "Biff_records/AxisParent.h"
#include "Biff_records/Series.h"
#include "Biff_records/BRAI.h"
#include "Biff_records/SIIndex.h"
#include "Biff_records/DataFormat.h"
#include "Biff_records/Text.h"
#include "Biff_records/Pos.h"
#include "Biff_records/Pie.h"
#include "Biff_records/CrtLayout12.h"
#include "Biff_records/Area.h"
#include "Biff_records/Line.h"
#include "Biff_records/Bar.h"
#include "Biff_records/Radar.h"
#include "Biff_records/RadarArea.h"
#include "Biff_records/HeaderFooter.h"
#include "Biff_records/MarkerFormat.h"
#include "Biff_records/Chart3DBarShape.h"
#include "Biff_records/SeriesText.h"
#include "Biff_records/ObjectLink.h"
#include "Biff_records/SerAuxErrBar.h"
#include "Biff_records/SerAuxTrend.h"
#include "Biff_records/DropBar.h"
#include "Biff_records/ShtProps.h"
#include "Biff_records/Chart3d.h"
#include "Biff_records/ChartFormat.h"
#include "Biff_records/Legend.h"
#include "Biff_records/AttachedLabel.h"
#include "Biff_records/DataLabExtContents.h"
#include "Biff_records/CrtLine.h"
#include "Biff_records/Dat.h"
#include "Biff_records/Chart.h"
#include "Biff_records/ExternSheet.h"
#include "Biff_records/FrtFontList.h"
#include "Biff_records/ChartFrtInfo.h"
#include "Biff_records/SerParent.h"

#include "Biff_unions/FONTLIST.h"
#include "Biff_unions/PAGESETUP.h"
#include "Biff_unions/BACKGROUND.h"
#include "Biff_unions/PROTECTION_COMMON.h"
#include "Biff_unions/OBJECTS.h"
#include "Biff_unions/CHARTFOMATS.h"
#include "Biff_unions/SERIESDATA.h"
#include "Biff_unions/WINDOW.h"
#include "Biff_unions/CUSTOMVIEW.h"
#include "Biff_unions/CRTMLFRT.h"
#include "Biff_unions/FRAME.h"
#include "Biff_unions/ATTACHEDLABEL.h"
#include "Biff_unions/SERIESFORMAT.h"
#include "Biff_unions/CRT.h"
#include "Biff_unions/ChartStreams.h"
#include "Biff_unions/DROPBAR.h"
#include "Biff_unions/AXISPARENT.h"
#include "Biff_unions/AXES.h"
#include "Biff_unions/SS.h"
#include "Biff_unions/AI.h"
#include "Biff_unions/LD.h"
#include "Biff_unions/DAT.h"
#include "Biff_unions/PIVOTVIEW.h"
#include "Biff_unions/RECORD12.h"
#include "Biff_unions/ATTACHEDLABEL.h"
#include "Biff_unions/DFTTEXT.h"
#include "Biff_unions/AXS.h"
#include "Biff_unions/CRTMLFRT.h"

#include "../../Converter/XlsConverter.h"
#include "../../Converter/xlsx_conversion_context.h"


namespace XLS
{;


ChartSheetSubstream::ChartSheetSubstream(const size_t ws_index) : CommonSubstream(ws_index)
{
}


ChartSheetSubstream::~ChartSheetSubstream()
{
}


BaseObjectPtr ChartSheetSubstream::clone()
{
	return BaseObjectPtr(new ChartSheetSubstream(*this));
}


/*
CHARTSHEET = BOF CHARTSHEETCONTENT

CHARTSHEETCONTENT = [WriteProtect] [SheetExt] [WebPub] *HFPicture PAGESETUP PrintSize [HeaderFooter]
					[BACKGROUND] *Fbi *Fbi2 [ClrtClient] [PROTECTION] [Palette] [SXViewLink] 
					[PivotChartBits] [SBaseRef] [MsoDrawingGroup] OBJECTS Units CHARTFOMATS SERIESDATA 
					*WINDOW *CUSTOMVIEW [CodeName] [CRTMLFRT] EOF
*/
const bool ChartSheetSubstream::loadContent(BinProcessor& proc)
{
	global_info_ = proc.getGlobalWorkbookInfo();
	global_info_->current_sheet = ws_index_ + 1; 
	
	int count = 0 ;

	if(!proc.mandatory<BOF>())
	{
		return false;
    }
	
	while (true)
	{
		CFRecordType::TypeId type = proc.getNextRecordType();
		
		//Log::warning(CFRecordType::getStringById(type));

		if (type == rt_NONE || proc.isBOF(type)) break;
		if (type == rt_EOF) 
		{
			proc.mandatory<EOF_T>();
			break;
		}

		switch(type)
		{
			case rt_WriteProtect:		
			{
				if (proc.optional<WriteProtect>())
				{
					m_WriteProtect = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_SheetExt:			
			{
				if (proc.optional<SheetExt>())
				{
					m_SheetExt = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_WebPub:				proc.optional<WebPub>();		break;
			case rt_HFPicture:
			{
				count = proc.repeated<HFPicture>(0, 0);	
				while(count > 0)
				{
					m_arHFPicture.insert(m_arHFPicture.begin(), elements_.back());
					elements_.pop_back();
					count--;
				}
			}break;		
			case rt_Header:
			case rt_Footer:		
			case rt_BottomMargin:
			case rt_TopMargin:
			case rt_LeftMargin:
			case rt_RightMargin:
			{
				if (proc.mandatory<PAGESETUP>())
				{
					m_PAGESETUP = elements_.back();
					elements_.pop_back();
				}
			}break;			
			case rt_PrintSize:
			{
				if (proc.mandatory<PrintSize>())
				{
					m_PrintSize = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_HeaderFooter:		
			{
				if (proc.optional<HeaderFooter>())
				{
					if (PAGESETUP* page_setup = dynamic_cast<PAGESETUP*>(m_PAGESETUP.get()))
						page_setup->m_HeaderFooter = elements_.back();
					elements_.pop_back();
				}
				count = proc.repeated<RECORD12>	(0, 0);		
				while(count > 0)
				{
					m_arRECORD12.insert(m_arRECORD12.begin(), elements_.back());
					elements_.pop_back();
					count--;
				}
			}break;		
			case rt_BkHim:
			{
				if (proc.optional<BACKGROUND>())
				{
					m_BACKGROUND = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_Fbi:
			{
				count = proc.repeated<Fbi>(0, 0);
				while(count > 0)
				{
					m_arFbi.insert(m_arFbi.begin(), elements_.back());
					elements_.pop_back();
					count--;
				}
			}break;
			case rt_Fbi2:
			{
				count = proc.repeated<Fbi2>(0, 0);
				while(count > 0 && m_arFbi.empty())//??? divide
				{
					m_arFbi.insert(m_arFbi.begin(), elements_.back());
					elements_.pop_back();
					count--;
				}
			}break;

			case rt_ClrtClient:			proc.optional<ClrtClient>();		break;
			
			case rt_Protect:	
			case rt_ScenarioProtect:
			case rt_ObjProtect:
			case rt_Password:										
			{
				if (proc.optional<PROTECTION_COMMON>())
				{
					m_PROTECTION = elements_.back();
					elements_.pop_back();
				}
			}break;			
			case rt_Palette:
			{
				if (proc.optional<Palette>())
				{
					m_Palette = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_SXViewLink:
			{
				if (proc.optional<SXViewLink>())
				{
					m_SXViewLink = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_PivotChartBits:		
			{
				if (proc.optional<PivotChartBits>())
				{
					m_PivotChartBits = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_SBaseRef:
			{				
				if (proc.optional<SBaseRef>())
				{
					m_SBaseRef = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_Obj:
			case rt_MsoDrawing:
			{
				MsoDrawingGroup mso_drawing_group(true);
				proc.optional(mso_drawing_group);

				OBJECTS objects(true);
				if (proc.mandatory(objects))
				{
					m_OBJECTS = elements_.back(); 
					elements_.pop_back();
				}
			}break;
			
			case rt_ExternSheet:
			{
				if (proc.optional<ExternSheet>())
				{
					m_ExternSheet = elements_.back(); 
					elements_.pop_back();
				}
			}break;
			case rt_Units:
			{
				if (proc.mandatory<Units>())
				{
					m_Units = elements_.back(); 
					elements_.pop_back();
				}	
			}break;
			
			case rt_Chart:
			{
				if ( proc.mandatory<CHARTFORMATS>() )
				{
					m_CHARTFORMATS = elements_.back();
					elements_.pop_back();

					recalc((CHARTFORMATS*)m_CHARTFORMATS.get());
				}
			}break;
			case rt_Dimensions:
			case rt_SIIndex:
			{
				if ( proc.mandatory<SERIESDATA>() )
				{
					m_SERIESDATA = elements_.back();
					elements_.pop_back();
					
					recalc((SERIESDATA*)m_SERIESDATA.get());
				}
			}break;

			case rt_Window2:
			{
				count = proc.repeated<WINDOW>(0, 0);
				while(count > 0)
				{
					m_arWINDOW.insert(m_arWINDOW.begin(), elements_.back());
					elements_.pop_back();
					count--;
				}
			}break;

			case rt_UserSViewBegin:
			{
				count = proc.repeated<CUSTOMVIEW>(0, 0);
				while(count > 0)
				{
					m_arCUSTOMVIEW.insert(m_arCUSTOMVIEW.begin(), elements_.back());
					elements_.pop_back();
					count--;
				}
			}break;
			
			case rt_CodeName:
			{
				if (proc.optional<CodeName>())
				{
					m_CodeName = elements_.back(); 
					elements_.pop_back();
				}
			}break;
			case rt_CrtMlFrt:
			{
				if (proc.optional<CRTMLFRT>())
				{
					m_arCRTMLFRT.push_back(elements_.back()); 
					elements_.pop_back();
				}
			}break;
			case rt_FrtFontList: //error in stream !!
			{
				count = proc.repeated<FONTLIST>(0, 0);
				while(count > 0)
				{
					elements_.pop_back();
					count--;
				}
			}break;
			case rt_ChartFrtInfo: 
			{
				//skipped record 
				count = proc.repeated<ChartFrtInfo>(0, 0);
			}break;
			default://unknown .... skip					
			{
				proc.SkipRecord();	
			}break;
		}
	}
	LoadHFPicture();

	return true;
}

const bool ChartSheetSubstream::saveContent(BinProcessor& proc)
{
	auto globInfo = proc.getGlobalWorkbookInfo();
	{
		if(separate &&	globInfo->sheets_info.size() > globInfo->current_sheet)
		{
			globInfo->sheets_info.at(globInfo->current_sheet).StreamPos = proc.GetRecordPosition();
		}

		BOF bof;
		bof.dt= 0x0020;
		proc.mandatory(bof);
	}
	if(m_WriteProtect != nullptr)		{ proc.mandatory(*m_WriteProtect); }
	if(m_SheetExt != nullptr)			{ proc.mandatory(*m_SheetExt); }
	for(auto i : m_arHFPicture)
	{
		if(i != nullptr)				{ proc.mandatory(*i); }
	}
	if(m_PAGESETUP != nullptr)			{ proc.mandatory(*m_PAGESETUP); }
	if(m_PrintSize != nullptr)			{ proc.mandatory(*m_PrintSize); }
	else								{ proc.mandatory<PrintSize>(); }
	if(!m_arRECORD12.empty())
	{
		if(m_arRECORD12[0] != nullptr)	{ proc.mandatory(*m_arRECORD12[0]); }
	}
	if(m_BACKGROUND != nullptr)			{ proc.mandatory(*m_BACKGROUND); }
	for(auto i : m_arFbi)
	{
		if(i != nullptr)				{ proc.mandatory(*i); }
	}
	if(m_PROTECTION != nullptr)			{ proc.mandatory(*m_PROTECTION); }
	if(m_Palette != nullptr)			{ proc.mandatory(*m_Palette); }
	if(m_SXViewLink != nullptr)			{ proc.mandatory(*m_SXViewLink); }
	if(m_PivotChartBits != nullptr)		{ proc.mandatory(*m_PivotChartBits); }
	if(m_SBaseRef != nullptr)			{ proc.mandatory(*m_SBaseRef); }
	if(m_OBJECTS != nullptr)			{ proc.mandatory(*m_OBJECTS); }
	proc.mandatory<Units>();
	if(m_CHARTFORMATS != nullptr)		{ proc.mandatory(*m_CHARTFORMATS); }
	if(m_SERIESDATA != nullptr)			{ proc.mandatory(*m_SERIESDATA); }
	for(auto i : m_arWINDOW)
	{
		if(i != nullptr)				{ proc.mandatory(*i); }
	}
	for(auto i : m_arCUSTOMVIEW)
	{
		if(i != nullptr)				{ proc.mandatory(*i); }
	}
	if(m_CodeName != nullptr)			{ proc.mandatory(*m_CodeName); }
	proc.mandatory<EOF_T>();
	return true;
}

void ChartSheetSubstream::recalc(CHARTFORMATS* charts)
{
	if (charts == NULL) return;
	if (charts->m_arAXISPARENT.empty()) return;

	int ind_AXIS = 0;
	AXISPARENT* parent0 = dynamic_cast<AXISPARENT*>(charts->m_arAXISPARENT[ind_AXIS].get());

	int iCrt = -1;
	for (size_t i = 0; i < parent0->m_arCRT.size(); i++)
	{
		CRT* crt= dynamic_cast<CRT*>(parent0->m_arCRT[i].get());
		if (crt)
		{
			parent0->m_mapCRTIndex.insert(std::make_pair(crt->m_indexCrt, i));
		}
	}
	for (size_t i = 0 ; i < charts->m_arSERIESFORMAT.size(); i++)
	{
		SERIESFORMAT * series = dynamic_cast<SERIESFORMAT *>(charts->m_arSERIESFORMAT[i].get());
		if (series == NULL) continue;

		SerParent *parent = dynamic_cast<SerParent*>(series->m_SerParent.get());
		if ( (parent) && (parent->series > 0 && parent->series <= charts->m_arSERIESFORMAT.size()))
		{
			SERIESFORMAT *series_owner = dynamic_cast<SERIESFORMAT *>(charts->m_arSERIESFORMAT[parent->series - 1].get());
			if (series_owner)
			{
				series_owner->m_arSERIESFORMAT_ext.push_back(charts->m_arSERIESFORMAT[i]);	
				charts->m_arSERIESFORMAT[i] = BaseObjectPtr();
			}
		}
	}
	for (size_t i = 0 ; i < charts->m_arSERIESFORMAT.size(); i++)
	{
		SERIESFORMAT * series = dynamic_cast<SERIESFORMAT *>(charts->m_arSERIESFORMAT[i].get());
		if (series == NULL) continue;

		SerToCrt * serCrt = dynamic_cast<SerToCrt *>(series->m_SerToCrt.get());
		if ( serCrt == NULL) continue;

		iCrt = serCrt->id;

		while ((parent0->m_arCRT.size() <= static_cast<size_t>(iCrt)) && (static_cast<size_t>(ind_AXIS + 1) < charts->m_arAXISPARENT.size()) && (charts->m_arAXISPARENT.size() > 1))
		{
			parent0 = dynamic_cast<AXISPARENT*>(charts->m_arAXISPARENT[++ind_AXIS].get());

		}

		if (static_cast<size_t>(iCrt) >= parent0->m_arCRT.size() || iCrt < 0)
		{
			continue;
		}

		CRT * crt = dynamic_cast<CRT*>(parent0->m_arCRT[iCrt].get());
		
		std::map<int, std::vector<int>>::iterator it = m_mapTypeChart.find(iCrt);
		if (it == m_mapTypeChart.end())
		{
			std::vector<int> ser;
			ser.push_back(i);
			m_mapTypeChart.insert(std::make_pair(iCrt, ser));
		}
		else
		{
			it->second.push_back(i);
		}
	}
	for (size_t i = 0; i < parent0->m_arCRT.size(); i++)
	{
		std::map<int, std::vector<int>>::iterator it = m_mapTypeChart.find(i);
		if (it == m_mapTypeChart.end())
		{
			std::vector<int> ser;
			m_mapTypeChart.insert(std::make_pair(i, ser));
		}
	}
	for (auto& group : m_mapTypeChart)
	{
		const auto index = parent0->m_mapCRTIndex.find(group.first);
		CRT* crt = index != parent0->m_mapCRTIndex.end() ? dynamic_cast<CRT*>(parent0->m_arCRT[index->second].get()) : NULL;
		if (crt)
			crt->m_countSeries = group.second.size();
	}
}

void ChartSheetSubstream::recalc(SERIESDATA* data)
{
}

int ChartSheetSubstream::serialize(std::wostream & _stream)
{
	CHARTFORMATS	*chart_formats		= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	if (!chart_formats) return 0;

	AreaFormat		*chart_area_format	= NULL;
	FRAME			*chart_frame		= dynamic_cast<FRAME*>(chart_formats->m_FRAME.get());
	if (chart_frame) chart_area_format	= dynamic_cast<AreaFormat*>(chart_frame->m_AreaFormat.get());

	ShtProps		*sht_props			= dynamic_cast<ShtProps*>(chart_formats->m_ShtProps.get());
	Chart			*chart_rect			= dynamic_cast<Chart*>(chart_formats->m_ChartRect.get());
	
	DFTTEXT *default_text = (false == chart_formats->m_arDFTTEXT.empty()) ? dynamic_cast<DFTTEXT*>(chart_formats->m_arDFTTEXT[0].get()) : NULL; 

	std::wstring namePivotTable;
	CP_XML_WRITER(_stream)    
	{
		CP_XML_NODE(L"c:date1904")
		{
			CP_XML_ATTR(L"val", global_info_->bDate1904 ? 1 : 0);
		}
		std::wstring language = L"en-US";
		CRTMLFRT::GetString(m_arCRTMLFRT, CRTMLFRT::settingLanguage, language);

		CP_XML_NODE(L"c:lang")
		{
			CP_XML_ATTR(L"val", language);
		}

		CP_XML_NODE(L"c:roundedCorners") 
		{
			if ((chart_area_format) && (chart_area_format->fInvertNeg))	CP_XML_ATTR(L"val", 1); //????
			else														CP_XML_ATTR(L"val", 0); 
		}
		double style = 2;
		CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingStyle, style);
		if (style >= 1 && style <= 48)
		{
			CP_XML_NODE(L"mc:AlternateContent")
			{
				CP_XML_ATTR(L"xmlns:mc", L"http://schemas.openxmlformats.org/markup-compatibility/2006");
				CP_XML_NODE(L"mc:Choice")
				{
					CP_XML_ATTR(L"Requires", L"c14");
					CP_XML_ATTR(L"xmlns:c14", L"http://schemas.microsoft.com/office/drawing/2007/8/2/chart");
					CP_XML_NODE(L"c14:style") { CP_XML_ATTR(L"val", 100 + (int)style); }
				}
				CP_XML_NODE(L"mc:Fallback")
				{
					CP_XML_NODE(L"c:style") { CP_XML_ATTR(L"val", (int)style); }
				}
			}
		}
		if (m_SXViewLink)
		{
			SXViewLink *link = dynamic_cast<SXViewLink*>(m_SXViewLink.get());

			CP_XML_NODE(L"c:pivotSource")
			{
				CP_XML_NODE(L"c:name")
				{
					std::wstring name = link->stPivotTable.value();
					
					std::wstring::size_type pos = name.find(L"]");
					std::wstring::size_type pos1 = name.find(L"!", pos);
					
					if (std::wstring::npos != pos1)
						namePivotTable = name.substr(pos1 + 1);

					if (std::wstring::npos != pos)
						name = L"[]" + name.substr(pos + 1);

					CP_XML_STREAM() << name;
				}
				CP_XML_NODE(L"c:fmtId")
				{
					CP_XML_ATTR(L"val", 0); 
				}
			}
		}
		CP_XML_NODE(L"c:chart")
		{
			if (false == namePivotTable.empty())
			{
				std::map<std::wstring, BaseObjectPtr>::iterator pFindTable = global_info_->mapPivotTableViews.find(namePivotTable);
				if (pFindTable != global_info_->mapPivotTableViews.end())
				{
				}
				//CP_XML_NODE(L"c:pivotFmts")
				//{
				//	CP_XML_NODE(L"c:pivotFmt")
				//	{
				//		CP_XML_NODE(L"c:idx")
				//		{
				//			CP_XML_ATTR(L"val", 0); 
				//			//<c:marker>
				//		}
				//	}
				//}
			
			}
			serialize_title		(CP_XML_STREAM());		
			serialize_3D		(CP_XML_STREAM());
			serialize_plot_area (CP_XML_STREAM());

			if (sht_props)
			{
				CP_XML_NODE(L"c:plotVisOnly") {	CP_XML_ATTR(L"val", sht_props->fPlotVisOnly ? 1 : 0); }

				int		blanks		= sht_props->mdBlank;
				double	own_blanks	= 0;
				if (CRTMLFRT::GetNumber(m_arCRTMLFRT, CRTMLFRT::settingBlanks, own_blanks))
				{
					if (own_blanks == 0x67)	blanks = 0;
					if (own_blanks == 0x69)	blanks = 2;
				}
				CP_XML_NODE(L"c:dispBlanksAs")
				{
					switch(blanks)
					{
					case 0:	CP_XML_ATTR(L"val", L"gap");	break;
					case 1:	CP_XML_ATTR(L"val", L"zero");	break;
					case 2:	CP_XML_ATTR(L"val", L"span");	break;
					}
				}
				double over_max = 0;
				CRTMLFRT::GetNumber(chart_formats->m_arCRTMLFRT, CRTMLFRT::settingLabelsOverMax, over_max);
				CP_XML_NODE(L"c:showDLblsOverMax") { CP_XML_ATTR(L"val", over_max != 0 ? 1 : 0); }
			}
		}
		if (chart_frame)
			chart_frame->serialize(_stream);
		else
		{
			CP_XML_NODE(L"c:spPr")
			{
				CP_XML_NODE(L"a:noFill");
				CP_XML_NODE(L"a:ln")
				{
					CP_XML_NODE(L"a:noFill");
				}
			}
		}
		if ((default_text) && (default_text->m_ATTACHEDLABEL))
		{
			ATTACHEDLABEL* attach_lablel = dynamic_cast<ATTACHEDLABEL*>(default_text->m_ATTACHEDLABEL.get());
			
			attach_lablel->serialize_txPr(_stream, chart_formats->m_TEXTPROPS);
		}
		if (PAGESETUP* page_setup = dynamic_cast<PAGESETUP*>(m_PAGESETUP.get()))
		{
			std::wstringstream print;
			if (!page_setup->chart_sheet) // else it is in the sheet
				page_setup->serialize(print, L"c:", true);

			if (!print.str().empty())
			{
				CP_XML_NODE(L"c:printSettings")
				{
					CP_XML_STREAM() << print.str();
				}
			}
		}
		if (m_SXViewLink)
		{
			CP_XML_NODE(L"c:extLst")
			{
				CP_XML_NODE(L"c:ext")
				{
					CP_XML_ATTR(L"uri", L"{781A3756-C4B2-4CAC-9D66-4F8BD8637D16}");
					CP_XML_ATTR(L"xmlns:c14", L"http://schemas.microsoft.com/office/drawing/2007/8/2/chart");
					CP_XML_NODE(L"c14:pivotOptions")
					{
						CP_XML_NODE(L"c14:dropZoneFilter")
						{
							CP_XML_ATTR(L"val", 1);
						}		
						CP_XML_NODE(L"c14:dropZoneCategories")
						{
							CP_XML_ATTR(L"val", 1);
						}
						CP_XML_NODE(L"c14:dropZoneData")
						{
							CP_XML_ATTR(L"val", 1);
						}
						CP_XML_NODE(L"c14:dropZoneSeries")
						{
							CP_XML_ATTR(L"val", 1);
						}
						CP_XML_NODE(L"c14:dropZonesVisible")
						{
							CP_XML_ATTR(L"val", 1);
						}
					}
				}
			}
		}
	}

	if (chart_rect)
	{
		global_info_->xls_converter->xlsx_context->get_drawing_context().set_absolute_anchor(
			0, 0, chart_rect->dx.dVal, chart_rect->dy.dVal);
		
	}
	return 0;
}
int ChartSheetSubstream::serialize_3D (std::wostream & _stream)
{
	CHARTFORMATS	*chart_formats		= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	if (!chart_formats) return 0;

	Chart3d *chart3D = NULL;
	std::vector<BaseObjectPtr> view_settings;

	AXS	*wall	= NULL;
	AXS	*floor	= NULL;

	for (size_t i = 0; i < chart_formats->m_arAXISPARENT.size(); i++)
	{
		AXISPARENT* parent		= dynamic_cast<AXISPARENT*>	(chart_formats->m_arAXISPARENT[i].get());
		AxisParent* ax_parent	= dynamic_cast<AxisParent*>	(parent->m_AxisParent.get());

		if (ax_parent->iax == 0) //primary axes
		{
			for (size_t i = 0 ; i < parent->m_arCRT.size() ; i++)
			{
				CRT* crt = dynamic_cast<CRT*>(parent->m_arCRT[i].get());
				if((crt) && (crt->m_Chart3d))
				{
					chart3D = dynamic_cast<Chart3d*>(crt->m_Chart3d.get());
					view_settings = crt->m_arCRTMLFRT;
					break;
				}
			}

			AXES * axes = dynamic_cast<AXES*> (parent->m_AXES.get());
			if (axes)
			{
				wall	= dynamic_cast<AXS*>(axes->m_Wall.get());
				floor	= dynamic_cast<AXS*>(axes->m_Floor.get());
			}
		}
	}
	if (!chart3D) return 0;

	CP_XML_WRITER(_stream)    
	{
		CP_XML_NODE(L"c:view3D")
		{
			std::vector<BaseObjectPtr> settings = chart_formats->m_arCRTMLFRT;
			settings.insert(settings.end(), view_settings.begin(), view_settings.end());

			double rotation_x = chart3D->anElev, rotation_y = chart3D->anRot, perspective = chart3D->pcDist;
			CRTMLFRT::GetNumber(settings, CRTMLFRT::settingRotationX, rotation_x);
			CRTMLFRT::GetNumber(settings, CRTMLFRT::settingRotationY, rotation_y);
			CRTMLFRT::GetNumber(settings, CRTMLFRT::settingPerspective, perspective);

			const bool pie = !chart3D->fNotPieChart;
			double height = pie ? chart3D->pcHeightPie : chart3D->pcHeight3D;
			double automatic = 0;
			const bool own_height = !CRTMLFRT::GetNumber(settings, CRTMLFRT::settingHeight, automatic) && height != 100;

			CP_XML_NODE(L"c:rotX") { CP_XML_ATTR (L"val", (int)rotation_x); }
			if (own_height && height >= 5 && height <= 500)
			{
				CP_XML_NODE(L"c:hPercent") { CP_XML_ATTR (L"val", (int)height); }
			}
			CP_XML_NODE(L"c:rotY") { CP_XML_ATTR (L"val", (int)rotation_y); }
			if (!pie)
			{
				CP_XML_NODE(L"c:depthPercent") { CP_XML_ATTR (L"val" , chart3D->pcDepth); }
			}
			double free_axes = 0;
			CRTMLFRT::GetNumber(settings, CRTMLFRT::settingNoRightAngle, free_axes);
			const bool in_perspective = pie || chart3D->fPerspective || free_axes != 0;

			CP_XML_NODE(L"c:rAngAx") { CP_XML_ATTR (L"val", in_perspective ? 0 : 1); }
			if (in_perspective && (int)perspective != 30)
			{
				CP_XML_NODE(L"c:perspective") { CP_XML_ATTR (L"val", (int)perspective); }
			}
		}
		const auto write_thickness = [&](std::wostream & stream, CRTMLFRT::Setting setting)
		{
			double thickness = 0;
			CRTMLFRT::GetNumber(chart_formats->m_arCRTMLFRT, setting, thickness);

			CP_XML_WRITER(stream)
			{
				CP_XML_NODE(L"c:thickness") { CP_XML_ATTR(L"val", (int)thickness); }
			}
		};
		
		CP_XML_NODE(L"c:floor")
		{
			write_thickness(CP_XML_STREAM(), CRTMLFRT::settingFloor);
			if (floor)
				floor->serialize_wall(CP_XML_STREAM());
		}
		CP_XML_NODE(L"c:sideWall")
		{
			write_thickness(CP_XML_STREAM(), CRTMLFRT::settingBackWall);
			if (wall)
			{
				std::wstringstream	shape;
				std::string			own_shape;
				const bool			drawing_ml = wall->serialize_wall(shape) == 1;

				// Excel 97 has one format for both walls
				if (!drawing_ml || !CRTMLFRT::GetStream(chart_formats->m_arCRTMLFRT, CRTMLFRT::settingSideWall, own_shape) ||
					!ChartStreams::WriteShapePackage(CP_XML_STREAM(), own_shape))
				{
					CP_XML_STREAM() << shape.str();
				}
			}
		}
		CP_XML_NODE(L"c:backWall")
		{
			write_thickness(CP_XML_STREAM(), CRTMLFRT::settingBackWall);
			if (wall)
				wall->serialize_wall(CP_XML_STREAM());
		}
	}
	return 0;
}
int ChartSheetSubstream::serialize_title (std::wostream & _stream)
{
	CHARTFORMATS	*chart_formats		= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	if (!chart_formats) return 0;

    BaseObjectPtr   attached_label	= chart_formats->find_label(1, 0xffff);
    //BaseObjectPtr   dft_text		= chart_formats->find_default_text(2);

	ATTACHEDLABEL * title_label = dynamic_cast<ATTACHEDLABEL *>(attached_label.get());
	if (title_label == NULL)
	{
		CP_XML_WRITER(_stream)
		{
			CP_XML_NODE(L"c:autoTitleDeleted") { CP_XML_ATTR (L"val", 0); }
		}
		return 0;
	}
	
	Text* text = dynamic_cast<Text*>(title_label->m_TextProperties.get());
	const bool deleted = text && text->fDeleted;

	CP_XML_WRITER(_stream)
	{
		if (!deleted)
		{
			CP_XML_NODE(L"c:title")
			{
				attached_label->serialize(CP_XML_STREAM());
			}
		}
		CP_XML_NODE(L"c:autoTitleDeleted")
		{
			CP_XML_ATTR (L"val", deleted ? 1 : 0);
		}
	}
	return 0;
}
int ChartSheetSubstream::serialize_legend (std::wostream & _stream, const std::wstring & legend_entries)
{
	CHARTFORMATS	*chart_formats		= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	if (!chart_formats || chart_formats->m_arAXISPARENT.empty()) return 0;

	AXISPARENT* parent0 = dynamic_cast<AXISPARENT*>(chart_formats->m_arAXISPARENT[0].get());
	if (parent0 == NULL) return 0;

	if (parent0->m_arCRT.size() < 1) return 0;

	//DAT* DAT_ = dynamic_cast<DAT*>(chart_formats->m_DAT.get());
	//Dat *dat_legend = NULL;
	//LD	*dat_ld		= NULL;
	//if (DAT_)
	//{
	//	dat_legend	= dynamic_cast<Dat*>(DAT_->m_Dat.get());
	//	dat_ld		= dynamic_cast<LD*>(DAT_->m_LD.get());
	//}
	
	//TODO deal with different types in one chart .. count the number of series
	std::map<int, std::vector<int>>::iterator it = m_mapTypeChart.begin();
	while (it != m_mapTypeChart.end())
	{
		CRT * crt = dynamic_cast<CRT*>(parent0->m_arCRT[it->first].get());
		if (crt == NULL)
		{
			++it;
			continue;
		}
		LD * ld = dynamic_cast<LD*>(crt->m_LD.get());
		if (ld == NULL)
		{
			++it;
			continue;
		}

		CP_XML_WRITER(_stream)    
		{
			CP_XML_NODE(L"c:legend")
			{
				ld->m_countSeries = it->second.size();
				ld->serialize(CP_XML_STREAM(), legend_entries);				
			}
		}
		break;
	}
	return 0;
}
int ChartSheetSubstream::serialize_plot_area (std::wostream & _stream)
{
	CHARTFORMATS	*chart_formats		= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	if (!chart_formats) return 0;

	AXISPARENT* parent0 = chart_formats->m_arAXISPARENT.empty() ? NULL : dynamic_cast<AXISPARENT*>(chart_formats->m_arAXISPARENT[0].get());
	if (parent0 == NULL)
	{
		// a chart without anything in it still has the area
		CP_XML_WRITER(_stream)
		{
			CP_XML_NODE(L"c:plotArea")
			{
				CP_XML_NODE(L"c:layout");
			}
		}
		return 0;
	}

	FRAME	*PlotAreaFRAME	= NULL;
	Pos		*PlotAreaPos	= NULL;

	AxisParent* ax_parent	= dynamic_cast<AxisParent*>	(parent0->m_AxisParent.get());
	AXES*		axes		= dynamic_cast<AXES*>		(parent0->m_AXES.get());

	if (ax_parent && (ax_parent->iax == 0) && axes) //primary axes
	{
		PlotAreaFRAME	= dynamic_cast<FRAME*>	(axes->m_PlotArea_FRAME.get());
		PlotAreaPos		= dynamic_cast<Pos*>	(parent0->m_Pos.get()); //outer plot area

		if (PlotAreaPos && !parent0->m_arCRT.empty())
		{
			CRT * crt = dynamic_cast<CRT*>(parent0->m_arCRT[0].get());
			if ((crt) && (	crt->m_iChartType == CHART_TYPE_Radar || 
							crt->m_iChartType == CHART_TYPE_RadarArea ||
							crt->m_iChartType == CHART_TYPE_Scatter))//yet?
			{
				PlotAreaPos->m_iLayoutTarget = 2; //inner
			}
		}
		
		if (PlotAreaPos && PlotAreaFRAME)
		{
			//FRAME *FRAME_ = dynamic_cast<FRAME*>	(chart_formats->m_FRAME.get());
			
			PlotAreaPos->m_Frame = PlotAreaFRAME->m_Frame;//FRAME_->m_Frame;
		}
	}

	ShtProps *sht_props = dynamic_cast<ShtProps*>(chart_formats->m_ShtProps.get());
	
	std::wstringstream stream_legend_entries;

	CP_XML_WRITER(_stream)    
	{
		CP_XML_NODE(L"c:plotArea")
		{
			if ((sht_props) && (sht_props->fAlwaysAutoPlotArea != false))
			{
				if (chart_formats->m_CrtLayout12A)
				{
					chart_formats->m_CrtLayout12A->serialize(CP_XML_STREAM());
				}
				else if (PlotAreaPos)
				{
					PlotAreaPos->serialize(CP_XML_STREAM());
				}
			}

			for (const BaseObjectPtr& item : chart_formats->m_arAXISPARENT)
				set_axes_data(dynamic_cast<AXISPARENT*>(item.get()), parent0);


			for (std::map<int, std::vector<int>>::iterator it = m_mapTypeChart.begin(); it != m_mapTypeChart.end(); ++it)
			{
				std::map<int, int>::iterator pFindIndexCrt = parent0->m_mapCRTIndex.find(it->first);
				
				if (pFindIndexCrt == parent0->m_mapCRTIndex.end())
					continue;

				CRT * crt = dynamic_cast<CRT*>(parent0->m_arCRT[pFindIndexCrt->second].get());

				ChartFormat	*format	= dynamic_cast<ChartFormat*>(crt->m_ChartFormat.get());
				AXISPARENT	*parent	= dynamic_cast<AXISPARENT*>(chart_formats->m_arAXISPARENT[crt->m_indAXISPARENT].get());

				const std::wstring chart_type = crt->getOoxChartType(); // sets the type of stock charts as well

				CP_XML_NODE(chart_type)
				{	
					crt->m_ChartType->serialize_attribute( CP_GET_XML_NODE());
					
					if (crt->m_iChartType == CHART_TYPE_Scatter)
					{
						serialize_scatter_style(CP_XML_STREAM(), crt);
					}
					else if (crt->m_iChartType == CHART_TYPE_Radar)
					{
						serialize_radar_style(CP_XML_STREAM(), crt, it->second);
					}
					else if (crt->m_iChartType == CHART_TYPE_Pie && crt->m_bIs3D)
					{
						// the angle of the first slice is the rotation of the view
					}
					else if (crt->m_iChartType != CHART_TYPE_Stock)
					{
						crt->m_ChartType->serialize(CP_XML_STREAM());
					}
					if (crt->m_iChartType == CHART_TYPE_Line)
					{
						if (!crt->m_bIs3D)
						{
							SS*				group_ss		= dynamic_cast<SS*>(crt->m_SS.get());
							MarkerFormat*	group_marker	= group_ss ? dynamic_cast<MarkerFormat*>(group_ss->m_MarkerFormat.get()) : NULL;

							if (!group_marker || group_marker->imk != 0)
							{
								CP_XML_NODE(L"c:marker") { CP_XML_ATTR(L"val", 1); }
							}
							CP_XML_NODE(L"c:smooth") { CP_XML_ATTR(L"val", 0); }
						}
					}
					if (crt->m_iChartType != CHART_TYPE_Stock && crt->m_iChartType != CHART_TYPE_Surf)
						format->serialize(CP_XML_STREAM());

					std::wstring			group_shape;
					std::vector<std::wstring>	series_shapes;
					if (crt->m_iChartType == CHART_TYPE_Bar && crt->m_bIs3D)
						group_shape = get_bar_shapes(crt, it->second, series_shapes);
					CP_XML_STREAM() << group_shape;

					for (size_t i = 0 ; i < it->second.size(); i++)
					{
						SERIESFORMAT * series = dynamic_cast<SERIESFORMAT *>(chart_formats->m_arSERIESFORMAT[it->second[i]].get());
						if (series == NULL)	continue;

						SS * series_ss = dynamic_cast<SS *>(series->m_SS.get());
						if (series_ss == NULL) continue;

						series_ss->apply_crt_ss(crt->m_SS);						
						series_ss->m_is3D = crt->m_bIs3D;

						if (crt->m_iChartType == CHART_TYPE_Pie			|| 
							crt->m_iChartType == CHART_TYPE_BopPop		||
							crt->m_iChartType == CHART_TYPE_Doughnut	|| 
							crt->m_iChartType == CHART_TYPE_Surf )
								series_ss->m_isVaried	= format->fVaried;

						DataFormat * series_data_format = dynamic_cast<DataFormat *>(series_ss->m_DataFormat.get());
						int series_id = series_data_format ? series_data_format->yi : it->second[i];

						Series * ser = dynamic_cast<Series *>(series->m_Series.get());
					
						CP_XML_NODE(L"c:ser")
						{				
							CP_XML_NODE(L"c:idx")	{ CP_XML_ATTR (L"val" , series_data_format ? series_data_format->iss : series_id); }
							CP_XML_NODE(L"c:order")	{ CP_XML_ATTR (L"val" , series_id); }
							
							if (!series->m_arAI.empty())
							{
								series->m_arAI[0]->serialize(CP_XML_STREAM());
							}
							
							// only the outer ring of a doughnut can be exploded
							series_ss->m_isExploded = crt->m_iChartType != CHART_TYPE_Doughnut || i + 1 == it->second.size();
							for (const BaseObjectPtr& point : series->m_arPtSS)
							{
								if (SS* point_ss = dynamic_cast<SS*>(point.get()))
									point_ss->m_isExploded = series_ss->m_isExploded;
							}

							series_ss->serialize(CP_XML_STREAM(), crt->m_iChartType, -1);
							if (i < series_shapes.size() && series_shapes[i] != group_shape)
								CP_XML_STREAM() << series_shapes[i];

							if (crt->m_iChartType != CHART_TYPE_Surf)
							serialize_dPt(CP_XML_STREAM(), it->second[i], crt, (std::max)(ser->cValx, ser->cValy));//+bubbles
							
/*							if (arPivotData.empty() == false)
							{
								series->set_ref(arPivotData,  i * 2);
							}*/			

							if (series->m_arAI.size() > 1)
							{
								if (crt->m_iChartType == CHART_TYPE_Scatter ||
									crt->m_iChartType == CHART_TYPE_Bubble)
								{
									serialize_ser(L"c:xVal", CP_XML_STREAM(), series_id, series->m_arAI[2], ser->sdtX, ser->cValx);
									serialize_ser(L"c:yVal", CP_XML_STREAM(), series_id, series->m_arAI[1], ser->sdtY, ser->cValy);

									if (crt->m_iChartType == CHART_TYPE_Bubble && series->m_arAI.size() > 2)
										serialize_ser(L"c:bubbleSize", CP_XML_STREAM(), series_id, series->m_arAI[3], ser->sdtBSize, ser->cValBSize);
								}
								else
								{

									serialize_ser(L"c:cat", CP_XML_STREAM(), series_id, series->m_arAI[2], ser->sdtX, ser->cValx);
									serialize_ser(L"c:val", CP_XML_STREAM(), series_id, series->m_arAI[1], ser->sdtY, ser->cValy);
								}
							}
//-----------------------------------------------------------------------------------------------------------------------------------------
							serialize_trendlines(CP_XML_STREAM(), series);
							serialize_err_bars(CP_XML_STREAM(), series);
//-----------------------------------------------------------------------------------------------------------------------------------------
							std::wstringstream stream_dLbls;
							serialize_dLbls(stream_dLbls, it->second[i], crt);
		
							if (stream_dLbls.str().empty() == false)
							{
								CP_XML_NODE(L"c:dLbls")
								{	
									CP_XML_STREAM() << stream_dLbls.str();
								}
							}
							series_ss->serialize2(CP_XML_STREAM(), crt->m_iChartType); //xlsx features (
						}	
							
						series->serialize_legend(stream_legend_entries, it->second[i]); 
					}
					if (crt->m_iChartType != CHART_TYPE_Surf)
					{
						Pie* pie = dynamic_cast<Pie*>(crt->m_ChartType.get());

						CP_XML_NODE(L"c:dLbls")
						{
							serialize_no_labels(CP_XML_STREAM());
							bool labels = false;
							for (int index : it->second)
								labels = labels || chart_formats->find_label(4, index) || !chart_formats->find_labels(4, index).empty();

							if (pie || crt->m_iChartType == CHART_TYPE_BopPop)
							{
								CP_XML_NODE(L"c:showLeaderLines") { CP_XML_ATTR(L"val", pie && labels && !pie->fShowLdrLines ? 0 : 1); }
							}
						}
					}
					for (size_t i = 0 ; i < crt->m_arCrtLine.size(); i++)
					{
						CrtLine* crtLine = dynamic_cast<CrtLine*>(crt->m_arCrtLine[i].get());
						if (crtLine == NULL) continue;
						if (crtLine->id == 3) continue; // leaderLines in dLbls

						crtLine->m_iChartType = crt->m_iChartType;
						crtLine->serialize(CP_XML_STREAM());
					}	

					if (crt->m_DROPBAR[0] || crt->m_DROPBAR[1])
					{
						CP_XML_NODE(L"c:upDownBars")
						{
							DROPBAR*	bars	= dynamic_cast<DROPBAR*>((crt->m_DROPBAR[0] ? crt->m_DROPBAR[0] : crt->m_DROPBAR[1]).get());
							DropBar*	bar		= bars ? dynamic_cast<DropBar*>(bars->m_DropBar.get()) : NULL;
							if (bar)
							{
								CP_XML_NODE(L"c:gapWidth") { CP_XML_ATTR(L"val", bar->pcGap); }
							}
							if (crt->m_DROPBAR[0])
							{
								CP_XML_NODE(L"c:upBars")
								{
									crt->m_DROPBAR[0]->serialize(CP_XML_STREAM());
								}
							}
							if (crt->m_DROPBAR[1])
							{
								CP_XML_NODE(L"c:downBars")
								{
									crt->m_DROPBAR[1]->serialize(CP_XML_STREAM());		
								}
							}
						}
					}

					AXES * axes = dynamic_cast<AXES*>(parent->m_AXES.get());
					if (axes)
					{
						for (size_t a = 0 ; a < axes->m_arAxesId.size(); a++)
						{
							CP_XML_NODE(L"c:axId")
							{
								CP_XML_ATTR(L"val", axes->m_arAxesId[a].first);
							}
						}
					}
					//else error complex_29s.xls
				}
			}

			for (size_t i = 0; i < chart_formats->m_arAXISPARENT.size(); i++)
			{
				AXISPARENT* parent		= dynamic_cast<AXISPARENT*>	(chart_formats->m_arAXISPARENT[i].get());
				AxisParent* ax_parent	= parent ? dynamic_cast<AxisParent*>(parent->m_AxisParent.get()) : NULL;
				AXES*		axes		= parent ? dynamic_cast<AXES*>(parent->m_AXES.get()) : NULL;

				if (axes)
				{
					axes->serialize(CP_XML_STREAM(), ax_parent ? (ax_parent->iax != 0) : false); //secondary
				}
				//else error complex_29s.xls
			}

			if (chart_formats->m_DAT)
				chart_formats->m_DAT->serialize(CP_XML_STREAM());

			if (PlotAreaFRAME)
				PlotAreaFRAME->serialize(CP_XML_STREAM());
			else
			{
				CP_XML_NODE(L"c:spPr")
				{
					CP_XML_NODE(L"a:noFill");
					CP_XML_NODE(L"a:ln")
					{
						CP_XML_NODE(L"a:noFill");
					}
				}
			}		
		}	

		serialize_legend (_stream, stream_legend_entries.str());

	}
	return 0;
}
int ChartSheetSubstream::serialize_scatter_style(std::wostream & _stream, CRT *crt)
{
	bool bMarker = true, bSmooth = false, bLine = true;//TODO - since there are separate settings

	CP_XML_WRITER(_stream)
	{
		CP_XML_NODE(L"c:scatterStyle")
		{
			if (bLine)
			{
				if (bSmooth && bMarker)	CP_XML_ATTR (L"val" , L"smoothMarker");
				else if (bSmooth)		CP_XML_ATTR (L"val" , L"smooth");		
				else if (bMarker)		CP_XML_ATTR (L"val" , L"lineMarker");	
				else					CP_XML_ATTR (L"val" , L"line");	
			}
			else
			{
				if (bMarker)			CP_XML_ATTR (L"val" , L"marker");
				else					CP_XML_ATTR (L"val" , L"none");
			}
		}
	}
	return 0;
}
int ChartSheetSubstream::serialize_dPt(std::wostream & _stream, int id, CRT *crt, int count_point)
{
	if (crt == NULL) return 0;//1 (318).xls

	CHARTFORMATS	*chart_formats	= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	SERIESFORMAT	*series			= dynamic_cast<SERIESFORMAT *>(chart_formats->m_arSERIESFORMAT[id].get());

	ChartFormat		*format			= dynamic_cast<ChartFormat*>(crt->m_ChartFormat.get());

	std::map<int, bool> present_idx;

	CP_XML_WRITER(_stream)
	{
		for (size_t i = 0 ; i < series->m_arPtSS.size(); i++)
		{
			CP_XML_NODE(L"c:dPt")
			{
				SS			* series_ss				= dynamic_cast<SS *>(series->m_arPtSS[i].get());
				DataFormat	* series_data_format	= dynamic_cast<DataFormat *>(series_ss->m_DataFormat.get());

				series_ss->m_is3D		= crt->m_bIs3D;
				
				if (crt->m_iChartType == CHART_TYPE_Pie		|| 
					crt->m_iChartType == CHART_TYPE_BopPop	|| 
					crt->m_iChartType == CHART_TYPE_Doughnut || 
					crt->m_iChartType == CHART_TYPE_Surf )
						series_ss->m_isVaried	= format->fVaried;

				CP_XML_NODE(L"c:idx")
				{
					CP_XML_ATTR(L"val", series_data_format->xi);
					
					if (format->fVaried)
						present_idx.insert(std::make_pair(series_data_format->xi, true));
				}
				if (!series_ss->has_drawing_ml() && !series_ss->m_LineFormat && !series_ss->m_AreaFormat && !series_ss->m_GELFRAME)
					series_ss->m_isAutoFill = series_ss->m_isAutoLine = false;
				series_ss->serialize	(CP_XML_STREAM(), crt->m_iChartType, series_data_format->xi);
				//series_ss->serialize2(CP_XML_STREAM(), crt->m_iChartType); // 3d shape box isn't needed - Book 78 3D.xls
			}
		}

		bool varied = false;
		if (crt->m_iChartType == CHART_TYPE_Pie		|| 
			crt->m_iChartType == CHART_TYPE_BopPop	|| 
			crt->m_iChartType == CHART_TYPE_Doughnut || 
			crt->m_iChartType == CHART_TYPE_Surf )
				varied	= format->fVaried;	

		if (SS* format = dynamic_cast<SS*>(series->m_SS.get()))
		{
			if (format->has_drawing_ml()) varied = false; // the colors follow from the style of the chart
		}
		if (varied && present_idx.size() < static_cast<size_t>(count_point))
		{
			SS	* series_ss	= dynamic_cast<SS *>(series->m_SS.get());

			int vari_color = 0;
			for (int i = 0 ; i < count_point; i++)
			{
				std::map<int, bool>::iterator it = present_idx.find(i);
				
				if (it == present_idx.end())
				{
					CP_XML_NODE(L"c:dPt")
					{
						CP_XML_NODE(L"c:idx")
						{
							CP_XML_ATTR(L"val", i );
						}
						series_ss->serialize_default(CP_XML_STREAM(), crt->m_iChartType, i/*vari_color++*/);
					}
				}
			}

		}
	}
	return 0;
}

void ChartSheetSubstream::set_axes_data(AXISPARENT* parent, AXISPARENT* owner)
{
	CHARTFORMATS*	chart_formats	= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	AXES*			axes			= parent ? dynamic_cast<AXES*>(parent->m_AXES.get()) : NULL;
	if (!chart_formats || !axes || !owner) return;

	bool found = false;
	for (const auto& group : m_mapTypeChart)
	{
		const auto index = owner->m_mapCRTIndex.find(group.first);
		if (index == owner->m_mapCRTIndex.end()) continue;

		CRT* crt = dynamic_cast<CRT*>(owner->m_arCRT[index->second].get());
		if (!crt || chart_formats->m_arAXISPARENT[crt->m_indAXISPARENT].get() != parent) continue;

		Bar*	bar		= dynamic_cast<Bar*>(crt->m_ChartType.get());
		Line*	line	= dynamic_cast<Line*>(crt->m_ChartType.get());
		Area*	area	= dynamic_cast<Area*>(crt->m_ChartType.get());

		if (bar && bar->fTranspose)
			axes->m_bTranspose = true;
		if (crt->m_iChartType == CHART_TYPE_Radar || crt->m_iChartType == CHART_TYPE_RadarArea)
		{
			Radar*		radar	= dynamic_cast<Radar*>(crt->m_ChartType.get());
			RadarArea*	filled	= dynamic_cast<RadarArea*>(crt->m_ChartType.get());

			axes->m_bRadar			= true;
			axes->m_bRadarLabels	= (radar && radar->fRdrAxLab) || (filled && filled->fRdrAxLab);
		}

		if (found || group.second.empty()) continue;

		SERIESFORMAT* series = dynamic_cast<SERIESFORMAT*>(chart_formats->m_arSERIESFORMAT[group.second.front()].get());
		if (!series) continue;

		const auto get_format = [series](size_t i) -> _UINT16
		{
			AI*		data	= i < series->m_arAI.size() ? dynamic_cast<AI*>(series->m_arAI[i].get()) : NULL;
			BRAI*	link	= data ? dynamic_cast<BRAI*>(data->m_BRAI.get()) : NULL;
			return link ? link->ifmt : 0;
		};
		const bool		percent		= (bar && bar->f100) || (line && line->f100) || (area && area->f100);
		const _UINT16	percentage	= 9; // 0%

		axes->m_nValueFormat	= percent ? percentage : get_format(1);
		axes->m_nCategoryFormat	= get_format(2);
		found = true;
	}
}

std::wstring ChartSheetSubstream::get_bar_shapes(CRT* crt, const std::vector<int> & series, std::vector<std::wstring> & series_shapes)
{
	CHARTFORMATS*	chart_formats	= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	SS*				group			= dynamic_cast<SS*>(crt->m_SS.get());

	const auto get_shape = [](SS* format)
	{
		std::wstringstream shape;
		if (format && format->m_Chart3DBarShape)
			format->m_Chart3DBarShape->serialize(shape);
		return shape.str();
	};
	std::wstring group_shape = get_shape(group);

	for (int index : series)
	{
		SERIESFORMAT* item = dynamic_cast<SERIESFORMAT*>(chart_formats->m_arSERIESFORMAT[index].get());
		std::wstring shape = get_shape(item ? dynamic_cast<SS*>(item->m_SS.get()) : NULL);

		series_shapes.push_back(shape.empty() ? group_shape : shape);
	}
	if (!series_shapes.empty() && std::adjacent_find(series_shapes.begin(), series_shapes.end(), std::not_equal_to<std::wstring>()) == series_shapes.end())
		group_shape = series_shapes.front();

	return group_shape.empty() ? L"<c:shape val=\"box\"/>" : group_shape;
}

void ChartSheetSubstream::serialize_radar_style(std::wostream & _stream, CRT *crt, const std::vector<int> & series)
{
	CHARTFORMATS* chart_formats = dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());

	bool markers = false;
	for (int index : series)
	{
		SERIESFORMAT*	item	= dynamic_cast<SERIESFORMAT*>(chart_formats->m_arSERIESFORMAT[index].get());
		SS*				format	= item ? dynamic_cast<SS*>(item->m_SS.get()) : NULL;
		if (!format) continue;

		format->apply_crt_ss(crt->m_SS);
		MarkerFormat* marker = dynamic_cast<MarkerFormat*>(format->m_MarkerFormat.get());
		if (!marker || marker->imk != 0) markers = true;
	}
	CP_XML_WRITER(_stream)
	{
		CP_XML_NODE(L"c:radarStyle") { CP_XML_ATTR(L"val", markers ? L"marker" : L"standard"); }
	}
}

void ChartSheetSubstream::serialize_no_labels(std::wostream & _stream)
{
	CP_XML_WRITER(_stream)
	{
		CP_XML_NODE(L"c:showLegendKey")	{ CP_XML_ATTR (L"val" , 0); }
		CP_XML_NODE(L"c:showVal")		{ CP_XML_ATTR (L"val" , 0); }
		CP_XML_NODE(L"c:showCatName")	{ CP_XML_ATTR (L"val" , 0); }
		CP_XML_NODE(L"c:showSerName")	{ CP_XML_ATTR (L"val" , 0); }
		CP_XML_NODE(L"c:showPercent")	{ CP_XML_ATTR (L"val" , 0); }
		CP_XML_NODE(L"c:showBubbleSize"){ CP_XML_ATTR (L"val" , 0); }
	}
}

void ChartSheetSubstream::serialize_label(std::wostream & _stream, ATTACHEDLABEL* label, CRT *crt, bool point)
{
	const int		type		= crt->m_iChartType;
	Text*			text		= dynamic_cast<Text*>(label->m_TextProperties.get());
	AI*				content		= dynamic_cast<AI*>(label->m_AI.get());
	BRAI*			link		= content ? dynamic_cast<BRAI*>(content->m_BRAI.get()) : NULL;

	CP_XML_WRITER(_stream)
	{
		if (text && text->fDeleted)
		{
			CP_XML_NODE(L"c:delete") { CP_XML_ATTR(L"val", 1); }
			break;
		}
		if (link && link->fUnlinkedIfmt)
		{
			CP_XML_NODE(L"c:numFmt")
			{
				CP_XML_ATTR(L"formatCode", global_info_->GetNumFormat(link->ifmt));
				CP_XML_ATTR(L"sourceLinked", 0);
			}
		}
		if (point && label->m_CrtLayout12)
			label->serialize_layout(_stream);

		if (content)
			label->serialize(_stream, false);
		else
		{
			if (label->m_FRAME)
				label->m_FRAME->serialize(_stream);
			label->serialize_txPr(_stream);
		}
		if (text)
		{
			// Excel does not open a file with a position that the type of the chart does not have
			static const wchar_t* positions[] = { NULL, L"outEnd", L"inEnd", L"ctr", L"inBase", L"t", L"b", L"l", L"r", L"bestFit" };

			Bar* bar = dynamic_cast<Bar*>(crt->m_ChartType.get());

			std::wstring allowed;
			if (type == CHART_TYPE_Pie || type == CHART_TYPE_BopPop)
				allowed = L"1239";
			else if (crt->m_bIs3D)
				allowed = L"";
			else if (bar)
				allowed = bar->fStacked || bar->f100 ? L"234" : L"1234";
			else if (type == CHART_TYPE_Line || type == CHART_TYPE_Stock || type == CHART_TYPE_Scatter || type == CHART_TYPE_Bubble)
				allowed = L"35678";

			if (text->dlp > 0 && text->dlp < 10 && allowed.find((wchar_t)(L'0' + text->dlp)) != std::wstring::npos)
			{
				CP_XML_NODE(L"c:dLblPos") { CP_XML_ATTR(L"val", positions[text->dlp]); }
			}
		}
		CP_XML_NODE(L"c:showLegendKey") { CP_XML_ATTR(L"val", text && text->fShowKey ? 1 : 0); }

		if (label->m_DataLabExtContents)
			label->m_DataLabExtContents->serialize(_stream);
		else if (text)
		{
			text->is_area = type == CHART_TYPE_Area || type == CHART_TYPE_RadarArea;
			text->serialize(_stream);
		}
	}
}

int ChartSheetSubstream::serialize_dLbls (std::wostream & _stream, int id, CRT *crt)
{
	CHARTFORMATS	*chart_formats	= dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());
	SERIESFORMAT	*series			= dynamic_cast<SERIESFORMAT *>(chart_formats->m_arSERIESFORMAT[id].get());
	SS				*series_ss		= dynamic_cast<SS *>(series->m_SS.get());

	const std::vector<std::pair<int, BaseObjectPtr>> labels = chart_formats->find_labels(4, id);

	const BaseObjectPtr	label_ptr	= chart_formats->find_label(4, id);
	ATTACHEDLABEL		*label		= dynamic_cast<ATTACHEDLABEL*>(label_ptr.get());
	AttachedLabel		*old_label	= dynamic_cast<AttachedLabel*>(series_ss->m_AttachedLabel.get());

	const bool shown = old_label && (old_label->fShowValue || old_label->fShowPercent || old_label->fShowLabelAndPerc || old_label->fShowLabel ||
		old_label->fShowBubbleSizes || old_label->fShowSeriesName);

	if (!label && !shown && labels.empty()) return 0;

	CP_XML_WRITER(_stream)
	{
		for (const auto& item : labels)
		{
			ATTACHEDLABEL* point = dynamic_cast<ATTACHEDLABEL*>(item.second.get());
			if (!point) continue;

			CP_XML_NODE(L"c:dLbl")
			{
				CP_XML_NODE(L"c:idx") { CP_XML_ATTR(L"val", item.first); }
				serialize_label(CP_XML_STREAM(), point, crt, true);
			}
		}

		if (label)
		{
			Text* text = dynamic_cast<Text*>(label->m_TextProperties.get());
			serialize_label(_stream, label, crt, false);
			if (text && text->fDeleted) break;
		}
		else if (shown)
		{
			CP_XML_NODE(L"c:showLegendKey") { CP_XML_ATTR(L"val", 0); }
			old_label->is_area = crt->m_iChartType == CHART_TYPE_Area || crt->m_iChartType == CHART_TYPE_RadarArea;
			old_label->serialize(_stream);
		}
		else
			serialize_no_labels(_stream);

		Pie*		pie				= dynamic_cast<Pie*>(crt->m_ChartType.get());
		const bool	leader_lines	= (pie && pie->fShowLdrLines) || crt->m_iChartType == CHART_TYPE_BopPop;

		CP_XML_NODE(L"c:showLeaderLines") { CP_XML_ATTR(L"val", leader_lines ? 1 : 0); }

		for (const BaseObjectPtr& item : crt->m_arCrtLine)
		{
			CrtLine* line = dynamic_cast<CrtLine*>(item.get());
			if (!leader_lines || !line || line->id != 3) continue;

			line->m_iChartType = crt->m_iChartType;
			line->serialize(_stream);
		}
	}
	return 0;
}

void ChartSheetSubstream::serialize_trendlines(std::wostream & _stream, SERIESFORMAT* series)
{
	CHARTFORMATS* chart_formats = dynamic_cast<CHARTFORMATS*>(m_CHARTFORMATS.get());

	for (const BaseObjectPtr& item : series->m_arSERIESFORMAT_ext)
	{
		SERIESFORMAT*	extra	= dynamic_cast<SERIESFORMAT*>(item.get());
		SerParent*		parent	= extra ? dynamic_cast<SerParent*>(extra->m_SerParent.get()) : NULL;
		SerAuxTrend*	trend	= parent ? dynamic_cast<SerAuxTrend*>(parent->m_SerAuxTrend.get()) : NULL;
		if (!trend) continue;

		SS*			format		= dynamic_cast<SS*>(extra->m_SS.get());
		DataFormat*	data_format	= format ? dynamic_cast<DataFormat*>(format->m_DataFormat.get()) : NULL;
		AI*			name		= extra->m_arAI.empty() ? NULL : dynamic_cast<AI*>(extra->m_arAI[0].get());
		SeriesText*	name_text	= name ? dynamic_cast<SeriesText*>(name->m_SeriesText.get()) : NULL;

		const bool average = trend->regt == 4;

		CP_XML_WRITER(_stream)
		{
			CP_XML_NODE(L"c:trendline")
			{
				if (name_text && !name_text->stText.value().empty())
				{
					CP_XML_NODE(L"c:name") { CP_XML_STREAM() << XmlUtils::EncodeXmlString(name_text->stText.value()); }
				}
				if (format)
					format->serialize_line(CP_XML_STREAM());

				CP_XML_NODE(L"c:trendlineType")
				{
					switch(trend->regt)
					{
						case 1:		CP_XML_ATTR (L"val", L"exp");		break;
						case 2:		CP_XML_ATTR (L"val", L"log");		break;
						case 3:		CP_XML_ATTR (L"val", L"power");		break;
						case 4:		CP_XML_ATTR (L"val", L"movingAvg"); break;
						default:	CP_XML_ATTR (L"val", trend->ordUser > 1 ? L"poly" : L"linear");	break;
					}
				}
				if (trend->regt == 0 && trend->ordUser > 1)
				{
					CP_XML_NODE(L"c:order") { CP_XML_ATTR (L"val", (int)trend->ordUser); }
				}
				if (average)
				{
					CP_XML_NODE(L"c:period") { CP_XML_ATTR (L"val", (int)trend->ordUser); }
				}
				else
				{
					if (trend->numForecast.data.value != 0)
					{
						CP_XML_NODE(L"c:forward") { CP_XML_ATTR (L"val", STR::double2short(trend->numForecast.data.value)); }
					}
					if (trend->numBackcast.data.value != 0)
					{
						CP_XML_NODE(L"c:backward") { CP_XML_ATTR (L"val", STR::double2short(trend->numBackcast.data.value)); }
					}
					if (!trend->numIntercept.isNil())
					{
						CP_XML_NODE(L"c:intercept") { CP_XML_ATTR (L"val", STR::double2short(trend->numIntercept.getValue())); }
					}
				}
				CP_XML_NODE(L"c:dispRSqr")	{ CP_XML_ATTR (L"val", trend->fRSquared ? 1 : 0); }
				CP_XML_NODE(L"c:dispEq")	{ CP_XML_ATTR (L"val", trend->fEquation ? 1 : 0); }

				const BaseObjectPtr	label_ptr	= data_format ? chart_formats->find_label(4, data_format->yi) : BaseObjectPtr();
				ATTACHEDLABEL*		label		= dynamic_cast<ATTACHEDLABEL*>(label_ptr.get());

				if (label && !average && (trend->fRSquared || trend->fEquation))
				{
					CP_XML_NODE(L"c:trendlineLbl")
					{
						AI*		content	= dynamic_cast<AI*>(label->m_AI.get());
						BRAI*	link	= content ? dynamic_cast<BRAI*>(content->m_BRAI.get()) : NULL;

						if (label->m_CrtLayout12)
							label->serialize_layout(CP_XML_STREAM());

						CP_XML_NODE(L"c:numFmt")
						{
							CP_XML_ATTR(L"formatCode", global_info_->GetNumFormat(link ? link->ifmt : 0));
							CP_XML_ATTR(L"sourceLinked", 0);
						}
						if (content)
							label->serialize(CP_XML_STREAM(), false);
					}
				}
			}
		}
	}
}

void ChartSheetSubstream::serialize_err_bars(std::wostream & _stream, SERIESFORMAT* series)
{
	struct Bars
	{
		SERIESFORMAT* series = NULL;
		SerAuxErrBar* record = NULL;
	};
	Bars all[2][2]; // horizontal and vertical ones; plus and minus

	for (const BaseObjectPtr& item : series->m_arSERIESFORMAT_ext)
	{
		SERIESFORMAT*	extra	= dynamic_cast<SERIESFORMAT*>(item.get());
		SerParent*		parent	= extra ? dynamic_cast<SerParent*>(extra->m_SerParent.get()) : NULL;
		SerAuxErrBar*	record	= parent ? dynamic_cast<SerAuxErrBar*>(parent->m_SerAuxErrBar.get()) : NULL;

		if (record && record->sertm >= 1 && record->sertm <= 4)
		{
			Bars& bars = all[(record->sertm - 1) / 2][(record->sertm - 1) % 2];
			bars.series = extra;
			bars.record = record;
		}
	}
	for (int direction = 0; direction < 2; ++direction)
	{
		const Bars& plus	= all[direction][0];
		const Bars& minus	= all[direction][1];
		const Bars& any		= minus.record ? minus : plus; // Excel takes the format of these as well
		if (!any.record) continue;

		const bool custom = any.record->ebsrc == 4;

		CP_XML_WRITER(_stream)
		{
			CP_XML_NODE(L"c:errBars")
			{
				CP_XML_NODE(L"c:errDir")		{ CP_XML_ATTR(L"val", direction == 0 ? L"x" : L"y"); }
				CP_XML_NODE(L"c:errBarType")	{ CP_XML_ATTR(L"val", plus.record && minus.record ? L"both" : (plus.record ? L"plus" : L"minus")); }
				CP_XML_NODE(L"c:errValType")
				{
					switch(any.record->ebsrc)
					{
						case 1:		CP_XML_ATTR (L"val", L"percentage");break;
						case 2:		CP_XML_ATTR (L"val", L"fixedVal");	break;
						case 3:		CP_XML_ATTR (L"val", L"stdDev");	break;
						case 5:		CP_XML_ATTR (L"val", L"stdErr");	break;
						default:	CP_XML_ATTR (L"val", L"cust");		break;
					}
				}
				CP_XML_NODE(L"c:noEndCap") { CP_XML_ATTR (L"val", any.record->fTeeTop ? 0 : 1); }

				if (custom)
				{
					for (const Bars* bars : { &plus, &minus })
					{
						if (!bars->record || bars->series->m_arAI.size() < 2) continue;

						SS*			format		= dynamic_cast<SS*>(bars->series->m_SS.get());
						DataFormat*	data_format	= format ? dynamic_cast<DataFormat*>(format->m_DataFormat.get()) : NULL;

						serialize_ser(bars == &plus ? L"c:plus" : L"c:minus", CP_XML_STREAM(), data_format ? data_format->yi : 0,
							bars->series->m_arAI[1], 1, bars->record->cnum);
					}
				}
				else if (any.record->ebsrc != 5)
				{
					CP_XML_NODE(L"c:val") { CP_XML_ATTR (L"val", STR::double2short(any.record->numValue.data.value)); }
				}
				if (SS* format = dynamic_cast<SS*>(any.series->m_SS.get()))
					format->serialize_line(CP_XML_STREAM());
			}
		}
	}
}

int ChartSheetSubstream::serialize_ser (std::wstring sNodeSer, std::wostream & _stream, int series_id, const BaseObjectPtr & ai_, int type, int count)
{
	int result = 0;

	AI		* ai	= dynamic_cast<AI *>(ai_.get());
	BRAI	* brai	= dynamic_cast<BRAI *>(ai->m_BRAI.get());
	
	std::wstring formula = brai->formula.getAssembledFormula(true);
	
	int rt = brai->rt;
	bool b = brai->fUnlinkedIfmt;
	const std::wstring format_code = XmlUtils::EncodeXmlString(global_info_->GetNumFormat(brai->ifmt));

	//id
// 0 - name
// 1 - val || yVal
// 2 - cat || xVal
// 3 - bubble size
	SERIESDATA * series_data = dynamic_cast<SERIESDATA *>(m_SERIESDATA.get());
	SIIndex		* series_cash = NULL;

	for (size_t i = 0; (series_data) && (i < series_data->m_arSIIndex.size()); i++)
	{
		SIIndex * si_in = dynamic_cast<SIIndex *>(series_data->m_arSIIndex[i].get());

		int a1 = si_in->numIndex;
		int a2 = brai->id;
		if (a1 == a2)
		{
			if (si_in->m_arData.empty() == false)
			{
				series_cash = si_in;
			}
			break;
		}
	}
	std::wstringstream _stream_cash;
	int count_found = 0;
	
	if ((series_cash) && (!series_cash->m_arData.empty()))
	{
		for (int i =0; i < count; i++)
		{
			CellRef ref( i, series_id , true, true);
			if (series_cash->serialize(_stream_cash, i, ref.toString()) == 1) count_found++;
		}
	}

	if ((formula.empty()) && count_found > 0)
	{
		std::wstring sNodeLit;
		if (type == 1 ) sNodeLit = L"c:numLit";
		if (type == 3 ) sNodeLit = L"c:strLit";

		CP_XML_WRITER(_stream)    
		{	
			CP_XML_NODE(sNodeSer) 
			{
				CP_XML_NODE(sNodeLit) 
				{
					if (type == 1)
					{
						CP_XML_NODE(L"c:formatCode") { CP_XML_STREAM() << format_code; }
					}

					CP_XML_NODE(L"c:ptCount")
					{
						CP_XML_ATTR(L"val", count); // count_found can't be used - there must be a maximum of all report points
					}
					CP_XML_STREAM() << _stream_cash.str();
				
					result = 1;
				}
			}
		}
	}
	else if (!formula.empty())
	{
		std::wstring sNodeRef;
		if (type == 1)	sNodeRef = L"c:numRef";
		if (type == 3)	sNodeRef = L"c:strRef";

		CP_XML_WRITER(_stream)    
		{	
			CP_XML_NODE(sNodeSer) 
			{
				CP_XML_NODE(sNodeRef) 
				{
					CP_XML_NODE(L"c:f")
					{
						CP_XML_STREAM() << XmlUtils::EncodeXmlString(formula);
					}
					if (count_found > 0)
					{
						if (type == 1)	sNodeRef = L"c:numCache";
						if (type == 3)	sNodeRef = L"c:strCache";
						CP_XML_NODE(sNodeRef) 
						{
							if (type == 1)
							{
								CP_XML_NODE(L"c:formatCode") { CP_XML_STREAM() << format_code; }
							}
							CP_XML_NODE(L"c:ptCount")
							{
								CP_XML_ATTR(L"val", count); // count_found can't be used - there must be a maximum of all report points
							}
							CP_XML_STREAM() << _stream_cash.str();
						}
					}
					result = 1;
				}
			}
		}
	}

	return result;
}

} // namespace XLS

