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

#include "OfficeArtClientAnchorSheet.h"

namespace ODRAW
{


OfficeArtClientAnchorSheet::OfficeArtClientAnchorSheet() :	OfficeArtRecord(0x00, ClientAnchor)
{
	_x = _y = _cx = _cy = 0;
}


XLS::BiffStructurePtr OfficeArtClientAnchorSheet::clone()
{
	return XLS::BiffStructurePtr(new OfficeArtClientAnchorSheet(*this));
}

void OfficeArtClientAnchorSheet::loadFields(XLS::CFRecord& record)
{
	global_info = record.getGlobalWorkbookInfo();
	
	if (record.getGlobalWorkbookInfo()->Version < 0x0600)
	{
		unsigned char flags = 0;
		record >> flags;
		fMove = GETBIT(flags, 0);
		fSize = GETBIT(flags, 1);
	}
	else
	{
		unsigned short flags = 0;
		record >> flags;
		
		fMove = GETBIT(flags, 0);
		fSize = GETBIT(flags, 1);
	}
	
	record >> colL >> dxL >> rwT >> dyT >> colR >> dxR >> rwB >> dyB;
}

void OfficeArtClientAnchorSheet::save(XLS::CFRecord& record)
{
	rh_own.recVer = 0;
	rh_own.recType = 0xF010;
	rh_own.recLen  = 0x00000012;
	record << rh_own;

	unsigned short flags = 0;
	SETBIT(flags, 0, fMove)
	SETBIT(flags, 1, fSize)
	record << flags << colL << dxL << rwT << dyT << colR << dxR << rwB << dyB;
}
void OfficeArtClientAnchorSheet::calculate()
{
	const XLS::GlobalWorkbookInfo::_sheet_info zero;
	const XLS::GlobalWorkbookInfo::_sheet_info* current = global_info->CurrentSheetInfo();
	const XLS::GlobalWorkbookInfo::_sheet_info& sheet_info = current ? *current : zero;

	_dxL = dxL / 1024. * global_info->ColumnWidth(sheet_info, colL);
	_dxR = dxR / 1024. * global_info->ColumnWidth(sheet_info, colR);
	_dyT = dyT / 256. * global_info->RowHeight(sheet_info, rwT);
	_dyB = dyB / 256. * global_info->RowHeight(sheet_info, rwB);
}
void OfficeArtClientAnchorSheet::calculate_1()
{
	const XLS::GlobalWorkbookInfo::_sheet_info zero;
	const XLS::GlobalWorkbookInfo::_sheet_info* current = global_info->CurrentSheetInfo();
	const XLS::GlobalWorkbookInfo::_sheet_info& sheet_info = current ? *current : zero;

	double x = _dxL, y = _dyT;
	for (int i = 0; i < colL; i++) x += global_info->ColumnWidth(sheet_info, i);
	for (int i = 0; i < rwT; i++) y += global_info->RowHeight(sheet_info, i);

	double cx = (double)_dxR - _dxL, cy = (double)_dyB - _dyT;
	for (int i = colL; i < colR; i++) cx += global_info->ColumnWidth(sheet_info, i);
	for (int i = rwT; i < rwB; i++) cy += global_info->RowHeight(sheet_info, i);

	_x = (int)x;
	_y = (int)y;
	_cx = (int)cx;
	_cy = (int)cy;
}

//-------------------------------------------------------------------------------------


OfficeArtChildAnchor::OfficeArtChildAnchor() :	OfficeArtRecord(0x00, ChildAnchor)
{
	_x = _y = _cx = _cy = 0;
}


XLS::BiffStructurePtr OfficeArtChildAnchor::clone()
{
	return XLS::BiffStructurePtr(new OfficeArtChildAnchor(*this));
}

void OfficeArtChildAnchor::loadFields(XLS::CFRecord& record)
{
	XLS::GlobalWorkbookInfoPtr global_info = record.getGlobalWorkbookInfo();
	
	record >> dxL >> dyT >> dxR >>  dyB;
	
//----------------------------------------------------------------------------------------------------
	_x	= (std::min)(dxL, dxR);
	_cx = (std::max)(dxL, dxR) - _x;
	
	_y	= (std::min)(dyT, dyB) ;	
	_cy = (std::max)(dyT, dyB) - _y;	


}

} // namespace XLS


