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

#include "GLOBALS.h"

#include "../Biff_records/DefColWidth.h"
#include "../Biff_records/DxGCol.h"
#include "../Biff_records/Protect.h"
#include "../Biff_records/CalcMode.h"
#include "../Biff_records/CalcCount.h"
#include "../Biff_records/CalcRefMode.h"
#include "../Biff_records/CalcIter.h"
#include "../Biff_records/CalcDelta.h"
#include "../Biff_records/CalcSaveRecalc.h"
#include "../Biff_records/HCenter.h"
#include "../Biff_records/VCenter.h"
#include "../Biff_records/PrintRowCol.h"
#include "../Biff_records/PrintGrid.h"
#include "../Biff_records/GridSet.h"
#include "../Biff_records/Guts.h"
#include "../Biff_records/DefaultRowHeight.h"
#include "../Biff_records/WsBool.h"
#include "../Biff_records/Sync.h"
#include "../Biff_records/LPr.h"
#include "../Biff_records/HorizontalPageBreaks.h"
#include "../Biff_records/VerticalPageBreaks.h"
#include "../Biff_records/Country.h"
#include "PAGESETUP.h"
#include "../../Auxiliary/HelpFunc.h"

namespace XLS
{
GLOBALS::GLOBALS() : is_dialog(false)
{
}
GLOBALS::~GLOBALS()
{
}
BaseObjectPtr GLOBALS::clone()
{
	return BaseObjectPtr(new GLOBALS(*this));
}

/*
GLOBALS = CalcMode CalcCount CalcRefMode CalcIter CalcDelta CalcSaveRecalc PrintRowCol PrintGrid GridSet 
			Guts DefaultRowHeight WsBool [Sync] [LPr] [HorizontalPageBreaks] [VerticalPageBreaks]
*/	
const bool GLOBALS::loadContent(BinProcessor& proc)
{
	global_info_ = proc.getGlobalWorkbookInfo();

	while (true)
	{
		CFRecordType::TypeId type = proc.getNextRecordType();
		
		if (type == rt_NONE) break;

		switch(type)
		{
			case rt_CalcMode:
			{
				if (proc.optional<CalcMode>())
				{
					m_CalcMode = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_CalcCount:
			{
				if (proc.optional<CalcCount>())
				{
					m_CalcCount = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_CalcRefMode:
			{
				if (proc.optional<CalcRefMode>())
				{
					m_CalcRefMode = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_CalcIter:
			{
				if (proc.optional<CalcIter>())
				{
					m_CalcIter = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_CalcDelta:
			{
				if (proc.optional<CalcDelta>())
				{
					m_CalcDelta = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_CalcSaveRecalc:
			{
				if (proc.optional<CalcSaveRecalc>())
				{
					m_CalcSaveRecalc = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_PrintRowCol:
			{
				if (proc.optional<PrintRowCol>())
				{
					m_PrintRowCol = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_PrintGrid:
			{
				if (proc.optional<PrintGrid>())
				{
					m_PrintGrid = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_GridSet:
			{
				if (proc.optional<GridSet>())
				{
					m_GridSet = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_Sync:			proc.optional<Sync>();				break;
			case rt_LPr:			proc.optional<LPr>();				break;
			case rt_Guts:
			{
				if (proc.optional<Guts>())
				{
					m_Guts = elements_.back();
					elements_.pop_back();
				}
			}break;			
			case rt_DefaultRowHeight:
			{
				if (proc.optional<DefaultRowHeight>())
				{
					m_DefaultRowHeight = elements_.back();
					elements_.pop_back();
				}
			}break;	
			case rt_WsBool:
			{
				WsBool wsbool(is_dialog);
				if (proc.optional(wsbool)) // The most interesting
				{
					m_WsBool = elements_.back();
					elements_.pop_back();
				}
			}break;				
			
			case rt_HorizontalPageBreaks:
			{
				if (proc.optional<HorizontalPageBreaks>())
				{
					m_HorizontalPageBreaks = elements_.back();
					elements_.pop_back();
				}
			}break;
			case rt_VerticalPageBreaks:
			{
				if (proc.optional<VerticalPageBreaks>())
				{
					m_VerticalPageBreaks = elements_.back();
					elements_.pop_back();
				}
			}break;
			default://unknown .... back	upper		
				return true;
		}
	}	

	return true;
}
const bool GLOBALS::saveContent(BinProcessor& proc)
{
    if(m_CalcMode != nullptr)
        proc.mandatory(*m_CalcMode);
    else
        proc.mandatory<CalcMode>();

    proc.optional<CalcCount>();

    if(m_CalcRefMode != nullptr)
        proc.mandatory(*m_CalcRefMode);
    else
        proc.mandatory<CalcRefMode>();

    proc.optional<CalcIter>();
    proc.optional<CalcDelta>();
    proc.optional<CalcSaveRecalc>();
    proc.optional<PrintRowCol>();
    proc.optional<PrintGrid>();
    proc.optional<GridSet>();

    if(m_Guts != nullptr)
        proc.mandatory(*m_Guts);
    else
        proc.mandatory<Guts>();
    if(m_DefaultRowHeight != nullptr)
        proc.mandatory(*m_DefaultRowHeight);
    else
        proc.mandatory<DefaultRowHeight>();
    if(m_WsBool != nullptr)
        proc.mandatory(*m_WsBool);
    else
        {
            WsBool wsbool(is_dialog);
            proc.mandatory(wsbool);
        }
    if(m_HorizontalPageBreaks != nullptr)
        proc.mandatory(*m_HorizontalPageBreaks);

    if(m_VerticalPageBreaks != nullptr)
        proc.mandatory(*m_VerticalPageBreaks);
    return true;
}
int GLOBALS::serialize_calcPr(std::wostream & stream)
{
	CalcMode		*mode		= dynamic_cast<CalcMode*>(m_CalcMode.get());
	CalcRefMode		*refs		= dynamic_cast<CalcRefMode*>(m_CalcRefMode.get());
	CalcIter		*iterate	= dynamic_cast<CalcIter*>(m_CalcIter.get());
	CalcCount		*count		= dynamic_cast<CalcCount*>(m_CalcCount.get());
	CalcDelta		*delta		= dynamic_cast<CalcDelta*>(m_CalcDelta.get());
	CalcSaveRecalc	*on_save	= dynamic_cast<CalcSaveRecalc*>(m_CalcSaveRecalc.get());

	if (!mode) return 0;

	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(L"calcPr")
		{
			if (global_info_ && global_info_->nCalcId > 0)
				CP_XML_ATTR(L"calcId", global_info_->nCalcId);

			if (mode->nAutoRecalc == 0)			CP_XML_ATTR(L"calcMode", L"manual");
			else if (mode->nAutoRecalc != 1)	CP_XML_ATTR(L"calcMode", L"autoNoTable");

			if (refs && !((bool)refs->fRef))					CP_XML_ATTR(L"refMode", L"R1C1");
			if (iterate && (bool)iterate->vfIter)			CP_XML_ATTR(L"iterate", 1);
			if (count && count->cIter != 100)					CP_XML_ATTR(L"iterateCount", count->cIter);
			if (delta && delta->numDelta.data.value != 0.001)	CP_XML_ATTR(L"iterateDelta", STR::double2short(delta->numDelta.data.value));
			if (global_info_ && !global_info_->bFullPrecision)	CP_XML_ATTR(L"fullPrecision", 0);
			if (global_info_ && global_info_->bUncalced)		CP_XML_ATTR(L"calcCompleted", 0);
			if (on_save && !((bool)on_save->fSaveRecalc))	CP_XML_ATTR(L"calcOnSave", 0);
			if (global_info_ && !global_info_->bConcurrentCalc)	CP_XML_ATTR(L"concurrentCalc", 0);
			if (global_info_ && global_info_->nCalcThreads > 0)	CP_XML_ATTR(L"concurrentManualCount", global_info_->nCalcThreads);
			if (global_info_ && global_info_->bForceFullCalc)	CP_XML_ATTR(L"forceFullCalc", 1);
		}
	}
	return 0;
}
int GLOBALS::serialize_print(std::wostream & stream, BaseObjectPtr page_setup)
{
	PAGESETUP	*page		= dynamic_cast<PAGESETUP*>(page_setup.get());
	PrintRowCol	*headings	= dynamic_cast<PrintRowCol*>(m_PrintRowCol.get());
	PrintGrid	*grid		= dynamic_cast<PrintGrid*>(m_PrintGrid.get());
	GridSet		*grid_set	= dynamic_cast<GridSet*>(m_GridSet.get());
	HCenter		*hcenter	= page ? dynamic_cast<HCenter*>(page->m_HCenter.get()) : NULL;
	VCenter		*vcenter	= page ? dynamic_cast<VCenter*>(page->m_VCenter.get()) : NULL;

	const bool print_headings	= headings && (bool)headings->printRwCol;
	const bool print_grid		= grid && grid->fPrintGrid;
	const bool no_grid_set		= grid_set && !grid_set->fGridSet;
	const bool horizontal		= hcenter && (bool)hcenter->hcenter;
	const bool vertical			= vcenter && (bool)vcenter->vcenter;

	if (!print_headings && !print_grid && !no_grid_set && !horizontal && !vertical) return 0;

	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(L"printOptions")
		{
			if (horizontal)		CP_XML_ATTR(L"horizontalCentered", 1);
			if (vertical)		CP_XML_ATTR(L"verticalCentered", 1);
			if (print_headings)	CP_XML_ATTR(L"headings", 1);
			if (print_grid)		CP_XML_ATTR(L"gridLines", 1);
			if (no_grid_set)	CP_XML_ATTR(L"gridLinesSet", 0);
		}
	}
	return 0;
}
int GLOBALS::serialize_formatPr(std::wostream & stream)
{
	CP_XML_WRITER(stream)    
    {
		CP_XML_NODE(L"sheetFormatPr")
		{
			if (m_DefaultRowHeight)
			{
				DefaultRowHeight* def_row = dynamic_cast<DefaultRowHeight*>(m_DefaultRowHeight.get());
				if (def_row)
				{
					CP_XML_ATTR(L"defaultRowHeight", def_row->miyRw / 20.);
					if (def_row->fUnsynced)	CP_XML_ATTR(L"customHeight", true);
					if (def_row->fDyZero)	CP_XML_ATTR(L"zeroHeight", true);
					if (def_row->fExAsc)	CP_XML_ATTR(L"thickTop", true);
					if (def_row->fExDsc)	CP_XML_ATTR(L"thickBottom", true);
				}

			}
			else
			{
				CP_XML_ATTR(L"defaultRowHeight", 14.4);
			}
			if (m_DefColWidth)
			{
				DefColWidth* def_col = dynamic_cast<DefColWidth*>(m_DefColWidth.get());
				CP_XML_ATTR(L"baseColWidth", def_col->cchdefColWidth);
			}		
			if (m_DxGCol)
			{
				DxGCol* def_col = dynamic_cast<DxGCol*>(m_DxGCol.get());
				CP_XML_ATTR(L"defaultColWidth", def_col->dxgCol / 256.);
			}

			if (m_Guts)
			{
				Guts * guts= dynamic_cast<Guts*>(m_Guts.get());

				if (guts->iLevelRwMac > 0)
					CP_XML_ATTR(L"outlineLevelRow", guts->iLevelRwMac);
				
				if (guts->iLevelColMac > 0)
					CP_XML_ATTR(L"outlineLevelCol", guts->iLevelColMac);
			}
		}
	}
	return 0;
}
} // namespace XLS

