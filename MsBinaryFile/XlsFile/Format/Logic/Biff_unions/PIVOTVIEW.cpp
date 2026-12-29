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

#include "PIVOTVIEW.h"
#include "PIVOTVIEWEX.h"
#include "PIVOTCORE.h"
#include "PIVOTFRT.h"
#include "PIVOTVD.h"
#include "PIVOTIVD.h"
#include "PIVOTPI.h"
#include "PIVOTLI.h"
#include "PIVOTEX.h"
#include "PIVOTADDL.h"
#include "PIVOTFORMAT.h"
#include "PIVOTFRT9.h"
#include "PIVOTCACHEDEFINITION.h"
#include "DBQUERY.h"
#include "SXSRC.h"

#include "../Biff_records/SXDI.h"
#include "../Biff_records/SxView.h"
#include "../Biff_records/SXAddl.h"
#include "../Biff_records/SXEx.h"
#include "../Biff_records/SxFormat.h"
#include "../Biff_records/SxDXF.h"
#include "../Biff_records/SXViewEx9.h"
#include "../Biff_records/SXStreamID.h"
#include "../Biff_records/QsiSXTag.h"
#include "PIVOTCACHE.h"
#include "FDB.h"
#include "../Biff_records/SXFDB.h"

namespace XLS
{

PIVOTVIEW::PIVOTVIEW()
{
	indexStream = -1;
	indexCache	= -1;
}

PIVOTVIEW::~PIVOTVIEW()
{
}

BaseObjectPtr PIVOTVIEW::clone()
{
	return BaseObjectPtr(new PIVOTVIEW(*this));
}

// PIVOTVIEW = PIVOTCORE [PIVOTFRT]
const bool PIVOTVIEW::loadContent(BinProcessor& proc)
{
	global_info_ = proc.getGlobalWorkbookInfo();

	if(!proc.mandatory<PIVOTCORE>())
	{
		return false;
	}
	m_PIVOTCORE = elements_.back();
	elements_.pop_back();

	PIVOTCORE *core = dynamic_cast<PIVOTCORE*>(m_PIVOTCORE.get());
	
	SxView* view = dynamic_cast<SxView*>(core->m_SxView.get());
	if (view)
	{
		name = view->stTable.value();
	}
	
	if (proc.optional<PIVOTFRT>())
	{
		m_PIVOTFRT = elements_.back();
		elements_.pop_back();
	}
//-------------------------------------------------------------------------------------------------
	PIVOTCACHEDEFINITION* pivot_cache = static_cast<size_t>(view->iCache) < global_info_->arPIVOTCACHEDEFINITION.size() ? 
										dynamic_cast<PIVOTCACHEDEFINITION*>(global_info_->arPIVOTCACHEDEFINITION[view->iCache].get()) : NULL;
	if (pivot_cache)
	{
		SXSRC*			src			= dynamic_cast<SXSRC*>		(pivot_cache->m_SXSRC.get());
		SXStreamID *	stream_id	= dynamic_cast<SXStreamID*>	(pivot_cache->m_SXStreamID.get());
		PIVOTFRT*		frt			= dynamic_cast<PIVOTFRT*>	(m_PIVOTFRT.get());

		indexStream = stream_id ? stream_id->idStm : -1;

		if (frt && src)
		{
			pivot_cache->m_PIVOTADDL = frt->m_PIVOTADDL;

			PIVOTFRT9* frt9		= dynamic_cast<PIVOTFRT9*>(frt->m_PIVOTFRT9.get());
			if (frt9)
			{
				pivot_cache->m_PIVOTVIEWEX = frt9->m_PIVOTVIEWEX;

				DBQUERY * db_query	= dynamic_cast<DBQUERY*>(src->m_source.get());
				if (db_query)
				{
					QsiSXTag *qsiTag =dynamic_cast<QsiSXTag*>(frt9->m_QsiSXTag.get());
					if (qsiTag->fTensorEx)
					{
		//OLAP !!!
						src->bOLAP = true;
						core->bOLAP = true;
					}
					db_query->m_DBQUERYEXT = frt9->m_DBQUERYEXT;
				}
			}
		}
	}
	return true;
}

const bool PIVOTVIEW::saveContent(BinProcessor& proc)
{
    if(m_PIVOTCORE == nullptr)
        return false;
    proc.mandatory(*m_PIVOTCORE);
	if(m_PIVOTFRT != nullptr)
		proc.mandatory(*m_PIVOTFRT);
    return true;
}

// newer programs keep more about a field in records with the name it has in the cache
void PIVOTVIEW::add_field_info(PIVOTCORE* core, PIVOTADDL* added)
{
	if (!added) return;

	std::map<int, BaseObjectPtr>::iterator found = global_info_->mapPivotCacheStream.find(indexStream);
	PIVOTCACHE* cache = found != global_info_->mapPivotCacheStream.end() ? dynamic_cast<PIVOTCACHE*>(found->second.get()) : NULL;
	if (!cache) return;

	for (size_t i = 0; i < core->m_arPIVOTVD.size() && i < cache->m_arFDB.size(); ++i)
	{
		PIVOTVD*	field	= dynamic_cast<PIVOTVD*>(core->m_arPIVOTVD[i].get());
		FDB*		source	= dynamic_cast<FDB*>(cache->m_arFDB[i].get());
		SXFDB*		names	= source ? dynamic_cast<SXFDB*>(source->m_SXFDB.get()) : NULL;
		if (!field || !names) continue;

		const std::wstring name = names->stFieldName.value();

		for (const PIVOTADDL::_sxAddl& info : added->m_arSXADDLFIELD)
		{
			bool same = false;
			for (const BaseObjectPtr& element : info.elements)
			{
				SXAddl* record = dynamic_cast<SXAddl*>(element.get());
				if (!record || !record->content) continue;

				if (SXAddl_SXCField_SXDId* id = dynamic_cast<SXAddl_SXCField_SXDId*>(record->content.get()))
					same = id->stName.string.value() == name;
				else if (SXAddl_SXCField12_SXDId* id = dynamic_cast<SXAddl_SXCField12_SXDId*>(record->content.get()))
					same = id->stName.string.value() == name;
				else if (!same)
					break;
				else if (dynamic_cast<SXAddl_SXCField_SXDVer10Info*>(record->content.get()))
					field->m_info10 = record->content;
				else if (dynamic_cast<SXAddl_SXCField12_SXDVer12Info*>(record->content.get()))
					field->m_info12 = record->content;
				else if (dynamic_cast<SXAddl_SXCField12_SXDAutoshow*>(record->content.get()))
					field->m_autoshow12 = record->content;
			}
		}
	}
}

int PIVOTVIEW::serialize(std::wostream & strm)
{
	PIVOTCORE* core = dynamic_cast<PIVOTCORE*>(m_PIVOTCORE.get());
	if (!core) return 0;

	SxView* view = dynamic_cast<SxView*>(core->m_SxView.get());
	if (!view) return 0;

	PIVOTFRT*	frt			= dynamic_cast<PIVOTFRT*>(m_PIVOTFRT.get());
	PIVOTEX*	pivot_ex	= dynamic_cast<PIVOTEX*>(core->m_PIVOTEX.get());

	PIVOTADDL* addls	= frt ? dynamic_cast<PIVOTADDL*>(frt->m_PIVOTADDL.get()) : NULL;
    PIVOTFRT9* frt9		= frt ? dynamic_cast<PIVOTFRT9*>(frt->m_PIVOTFRT9.get()) : NULL;

	PIVOTVIEWEX* ex = frt9 ? dynamic_cast<PIVOTVIEWEX*>(frt9->m_PIVOTVIEWEX.get()) : NULL;

	SXEx						*view_ex	= pivot_ex ? dynamic_cast<SXEx*>(pivot_ex->m_SXEx.get()) : NULL;
    SXViewEx9					*view_ex9	= frt9 ? dynamic_cast<SXViewEx9*>(frt9->m_SXViewEx9.get()) : NULL;    
	SXAddl_SXCView_SXDVer10Info *view_ex10	= addls ? dynamic_cast<SXAddl_SXCView_SXDVer10Info*>(addls->m_SXAddl_SXCView_SXDVer10Info.get()) : NULL;
    SXAddl_SXCView_SXDVer12Info *view_ex12	= addls ? dynamic_cast<SXAddl_SXCView_SXDVer12Info*>(addls->m_SXAddl_SXCView_SXDVer12Info.get()) : NULL;

	std::map<int, int>::iterator pFindIndex = global_info_->mapPivotCacheIndex.find(indexStream);

	if (pFindIndex == global_info_->mapPivotCacheIndex.end())
		return 0;

	indexCache = pFindIndex->second;

	CP_XML_WRITER(strm)
	{
		CP_XML_NODE(L"pivotTableDefinition")
		{ 
			CP_XML_ATTR(L"xmlns", L"http://schemas.openxmlformats.org/spreadsheetml/2006/main");
			
			CP_XML_ATTR(L"name",				view->stTable.value()); 
			CP_XML_ATTR(L"cacheId",				indexCache); 
			if (view->sxaxis4Data.bRw)
			{
				CP_XML_ATTR(L"dataOnRows",		view->sxaxis4Data.bRw); 
			}
			CP_XML_ATTR(L"applyNumberFormats",	view->fAtrNum);
			CP_XML_ATTR(L"applyBorderFormats",	view->fAtrBdr); 
			CP_XML_ATTR(L"applyFontFormats",	view->fAtrFnt);
			CP_XML_ATTR(L"applyPatternFormats",	view->fAtrPat);
			CP_XML_ATTR(L"applyAlignmentFormats",	view->fAtrAlc);
			CP_XML_ATTR(L"applyWidthHeightFormats",	view->fAtrProc);
			if (!view->stData.value().empty())
			{
				CP_XML_ATTR(L"dataCaption",			view->stData.value()); 
			}
			if (view->ipos4Data >= 0)
				CP_XML_ATTR(L"dataPosition", view->ipos4Data);

			CP_XML_ATTR(L"useAutoFormatting",		view->fAutoFormat);

			const int auto_format = (view_ex9 && view_ex9->itblAutoFmt != 1) ? view_ex9->itblAutoFmt : view->itblAutoFmt;
			if (auto_format != 1)
				CP_XML_ATTR(L"autoFormatId",		auto_format);

			if (!view->fRwGrand)	CP_XML_ATTR(L"rowGrandTotals", 0);
			if (!view->fColGrand)	CP_XML_ATTR(L"colGrandTotals", 0);

			QsiSXTag* tag = frt9 ? dynamic_cast<QsiSXTag*>(frt9->m_QsiSXTag.get()) : NULL;
			if (tag)
			{
				if (tag->verSxLastUpdated > 0)	CP_XML_ATTR(L"updatedVersion", (int)tag->verSxLastUpdated);
				if (tag->verSxUpdatableMin > 0)	CP_XML_ATTR(L"minRefreshableVersion", (int)tag->verSxUpdatableMin);

				if (tag->fNoStencil && *tag->fNoStencil)				CP_XML_ATTR(L"showDropZones", 0);
				if (tag->fIncludeEmptyRw && *tag->fIncludeEmptyRw)		CP_XML_ATTR(L"showEmptyRow", 1);
				if (tag->fIncludeEmptyCol && *tag->fIncludeEmptyCol)	CP_XML_ATTR(L"showEmptyCol", 1);
			}
			if (view_ex9)
			{
				if (view_ex9->fPrintTitles)						CP_XML_ATTR(L"fieldPrintTitles", 1);
				if (view_ex9->fRepeatItemsOnEachPrintedPage)	CP_XML_ATTR(L"itemPrintTitles", 1);
				if (!view_ex9->chGrand.value().empty())			CP_XML_ATTR(L"grandTotalCaption", view_ex9->chGrand.value());
			}
			if (view_ex10)
			{
				CP_XML_ATTR(L"createdVersion", (int)view_ex10->bVerSxMacro);

				if (view_ex10->fNotVisualTotals)			CP_XML_ATTR(L"visualTotals", 0);
				if (view_ex10->fEnableDataEd)				CP_XML_ATTR(L"editData", 1);
				if (view_ex10->fDisableFList)				CP_XML_ATTR(L"disableFieldList", 1);
				if (view_ex10->fNotViewCalculatedMembers)	CP_XML_ATTR(L"showCalcMbrs", 0);
				if (view_ex10->fHideDDData)					CP_XML_ATTR(L"showDataDropDown", 0);
			}
			if (tag && tag->fHideTotAnnotation && *tag->fHideTotAnnotation) // set by Excel when they are shown
				CP_XML_ATTR(L"asteriskTotals", 1);

			if (!view_ex10 || !view_ex10->fDisplayImmediateItems)	CP_XML_ATTR(L"showItems", 0);
			if (!view_ex10 || !view_ex10->fPageMultipleItemLabel)	CP_XML_ATTR(L"showMultipleLabel", 0);

			if (view_ex12)
			{
				CP_XML_ATTR(L"indent", (int)view_ex12->cIndentInc);

				if (view_ex12->fPublished)				CP_XML_ATTR(L"published", 1);
				if (!view_ex12->fDefaultCompact)		CP_XML_ATTR(L"compact", 0);
				if (!view_ex12->fCompactData)			CP_XML_ATTR(L"compactData", 0);
				if (view_ex12->fDefaultOutline)			CP_XML_ATTR(L"outline", 1);
				if (view_ex12->fOutlineData)			CP_XML_ATTR(L"outlineData", 1);
				if (!view_ex12->fNewDropZones)			CP_XML_ATTR(L"gridDropZones", 1);
				if (view_ex12->fTurnOffImmersive)		CP_XML_ATTR(L"immersive", 0);
				if (view_ex12->fSingleFilterPerField)	CP_XML_ATTR(L"multipleFieldFilters", 0);
				if (view_ex12->fNonDefaultSortInFlist)	CP_XML_ATTR(L"fieldListSortAscending", 1);
				if (view_ex12->fDontUseCustomLists)		CP_XML_ATTR(L"customListSort", 0);
				if (view_ex12->fHideDrillIndicators)	CP_XML_ATTR(L"showDrill", 0);
				if (view_ex12->fPrintDrillIndicators)	CP_XML_ATTR(L"printDrill", 1);
				if (!view_ex12->fMemPropsInTips)		CP_XML_ATTR(L"showMemberPropertyTips", 0);
				if (view_ex12->fNoPivotTips)			CP_XML_ATTR(L"showDataTips", 0);
				if (view_ex12->fNoHeaders)				CP_XML_ATTR(L"showHeaders", 0);
			}
			else
			{
				// a table of an older program, with the layout those had
				CP_XML_ATTR(L"showMemberPropertyTips", 0);
				CP_XML_ATTR(L"indent", 0);
				CP_XML_ATTR(L"compact", 0);
				CP_XML_ATTR(L"compactData", 0);
				CP_XML_ATTR(L"gridDropZones", 1);
				if (view_ex9 && view_ex9->fLineMode)
				{
					CP_XML_ATTR(L"outline", 1);
					CP_XML_ATTR(L"outlineData", 1);
				}
			}
			if (addls)
			{
				SXAddl_SXCView_SXDId* rows		= dynamic_cast<SXAddl_SXCView_SXDId*>(addls->m_SXAddl_SXCView_SXDCompactRwHdr.get());
				SXAddl_SXCView_SXDId* columns	= dynamic_cast<SXAddl_SXCView_SXDId*>(addls->m_SXAddl_SXCView_SXDCompactColHdr.get());

				if (rows && !rows->stName.string.value().empty())
					CP_XML_ATTR(L"rowHeaderCaption", rows->stName.string.value());
				if (columns && !columns->stName.string.value().empty())
					CP_XML_ATTR(L"colHeaderCaption", columns->stName.string.value());
			}
			if (view_ex)
			{
				if (!view_ex->fEnableWizard)			CP_XML_ATTR(L"enableWizard", 0);
				if (!view_ex->fEnableDrilldown)			CP_XML_ATTR(L"enableDrill",	0);
				if (!view_ex->fEnableFieldDialog)		CP_XML_ATTR(L"enableFieldProperties", 0);
				if (!view_ex->fPreserveFormatting)		CP_XML_ATTR(L"preserveFormatting", 0);
				if (view_ex->fMergeLabels)				CP_XML_ATTR(L"mergeItem", 1);
				if (view_ex->fSubtotalHiddenPageItems)	CP_XML_ATTR(L"subtotalHiddenItems", 1);
				if (view_ex->fAcrossPageLay)			CP_XML_ATTR(L"pageOverThenDown", 1);
				if (view_ex->cWrapPage > 0)				CP_XML_ATTR(L"pageWrap", (int)view_ex->cWrapPage);
				if (view_ex->fDisplayErrorString)		CP_XML_ATTR(L"showError", 1);
				if (!view_ex->fDisplayNullString)		CP_XML_ATTR(L"showMissing", 0);

				if (!view_ex->stError.value().empty())			CP_XML_ATTR(L"errorCaption",	view_ex->stError.value());
				if (!view_ex->stDisplayNull.value().empty())	CP_XML_ATTR(L"missingCaption",	view_ex->stDisplayNull.value());
				if (!view_ex->stTag.value().empty())			CP_XML_ATTR(L"tag",				view_ex->stTag.value());
				if (!view_ex->stPageFieldStyle.value().empty())	CP_XML_ATTR(L"pageStyle",		view_ex->stPageFieldStyle.value());
				if (!view_ex->stTableStyle.value().empty())		CP_XML_ATTR(L"pivotTableStyle",	view_ex->stTableStyle.value());
				if (!view_ex->stVacateStyle.value().empty())	CP_XML_ATTR(L"vacatedStyle",	view_ex->stVacateStyle.value());
			}

			CP_XML_NODE(L"location")
			{
				CP_XML_ATTR(L"ref", view->ref.toString());
				CP_XML_ATTR(L"firstHeaderRow", view->rwFirstHead - view->ref.rowFirst );
				CP_XML_ATTR(L"firstDataRow", view->rwFirstData - view->ref.rowFirst);
				CP_XML_ATTR(L"firstDataCol", view->colFirstData - view->ref.columnFirst); 

				if (view->cDimPg > 0)
				{
					CP_XML_ATTR(L"rowPageCount", view_ex && view_ex->crwPage > 0 ? (int)view_ex->crwPage : (int)view->cDimPg);
					CP_XML_ATTR(L"colPageCount", view_ex && view_ex->ccolPage > 0 ? (int)view_ex->ccolPage : 1);
				}
			}
			add_field_info(core, addls);
			if (!core->m_arPIVOTVD.empty())
			{
				CP_XML_NODE(L"pivotFields")
				{
					CP_XML_ATTR(L"count", view->cDim);//Sxvd 
					for (size_t i = 0; i <  core->m_arPIVOTVD.size(); i++)
					{
						core->m_arPIVOTVD[i]->serialize(CP_XML_STREAM());
					}
				}
			}
			size_t index_ivd = 0;
			size_t index_tli = 0;

			if (view->cDimRw > 0 && index_ivd < core->m_arPIVOTIVD.size())
			{
				CP_XML_NODE(L"rowFields")
				{
					CP_XML_ATTR(L"count", view->cDimRw);

					PIVOTIVD* ivd = dynamic_cast<PIVOTIVD*>(core->m_arPIVOTIVD[index_ivd].get());
					ivd->serialize(CP_XML_STREAM());
					index_ivd++;
				}
			}
			if (view->cRw > 0 && index_tli < core->m_arPIVOTLI.size())
			{
				CP_XML_NODE(L"rowItems")
				{
					CP_XML_ATTR(L"count", view->cRw);
					
					PIVOTLI* line = dynamic_cast<PIVOTLI*>(core->m_arPIVOTLI[index_tli].get());
					line->serialize(CP_XML_STREAM());
					index_tli++;
				}
			}
			if (view->cDimCol > 0 && index_ivd < core->m_arPIVOTIVD.size())
			{
				CP_XML_NODE(L"colFields")
				{
					CP_XML_ATTR(L"count", view->cDimCol);
					
					PIVOTIVD* ivd = dynamic_cast<PIVOTIVD*>(core->m_arPIVOTIVD[index_ivd].get());
					ivd->serialize(CP_XML_STREAM());
				}
			}
			if (view->cCol > 0 && index_tli < core->m_arPIVOTLI.size())
			{
				CP_XML_NODE(L"colItems")
				{
					CP_XML_ATTR(L"count", view->cCol);
					
					PIVOTLI* line = dynamic_cast<PIVOTLI*>(core->m_arPIVOTLI[index_tli].get());
					line->serialize(CP_XML_STREAM());
				}
			}
			if (core->m_PIVOTPI)
			{
				CP_XML_NODE(L"pageFields")
				{
					CP_XML_ATTR(L"count", view->cDimPg);
					
					core->m_PIVOTPI->serialize(CP_XML_STREAM());
				}
			}
			if (!core->m_arSXDI.empty())
			{
				CP_XML_NODE(L"dataFields")
				{
					CP_XML_ATTR(L"count", view->cDimData);
					for (size_t i = 0; i <  core->m_arSXDI.size(); i++)
					{
						core->m_arSXDI[i]->serialize(CP_XML_STREAM());
					}
				}
			}

			if (pivot_ex && !pivot_ex->m_arPIVOTFORMAT.empty())
			{
				CP_XML_NODE(L"formats")
				{
					CP_XML_ATTR(L"count", pivot_ex->m_arPIVOTFORMAT.size());
					for (const BaseObjectPtr& format : pivot_ex->m_arPIVOTFORMAT)
						format->serialize(CP_XML_STREAM());
				}
			}
			if (ex)
				ex->serialize_table_view(CP_XML_STREAM());
			
			SXAddl_SXCView_SXDTableStyleClient* table_style = addls ? dynamic_cast<SXAddl_SXCView_SXDTableStyleClient*>(addls->m_SXAddl_SXCView_SXDTableStyleClient.get()) : NULL;
			CP_XML_NODE(L"pivotTableStyleInfo")
			{
				if (table_style && !table_style->stName.value().empty())
					CP_XML_ATTR(L"name", table_style->stName.value());

				CP_XML_ATTR(L"showRowHeaders", table_style ? table_style->fRowHeaders : true);
				CP_XML_ATTR(L"showColHeaders", table_style ? table_style->fColumnHeaders : true);
				CP_XML_ATTR(L"showRowStripes", table_style ? table_style->fRowStrips : false);
				CP_XML_ATTR(L"showColStripes", table_style ? table_style->fColumnStrips : false);
				CP_XML_ATTR(L"showLastColumn", table_style ? table_style->fLastColumn : true);
			}
			if (addls)
				addls->serialize_filters(CP_XML_STREAM());
		}
	}

	return 0;
}

} // namespace XLS

