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
#pragma once

#include "../CompositeObject.h"

namespace XLS
{


// Logical representation of AXS union of records 
class AXS: public CompositeObject
{
	BASE_OBJECT_DEFINE_CLASS_NAME(AXS)
public:
	AXS();
	~AXS();

	BaseObjectPtr clone();

	virtual const bool loadContent(BinProcessor& proc);
	virtual const bool saveContent(BinProcessor& proc);

	int serialize		(std::wostream & _stream);
	int serialize_wall	(std::wostream & _stream);	// the wall or floor of a 3-D chart that belongs to the axis; 1 if it is from DrawingML
	bool is_deleted		() const;
	bool has_line		() const;
	void serialize_line	(std::wostream & _stream, BaseObjectPtr line);
	int serialize_rPr	(std::wostream & _stream, int iFmt, _CP_OPT(unsigned int) color, bool rtl, bool defRPr);

	GlobalWorkbookInfoPtr	pGlobalWorkbookInfoPtr;

	struct _axis_line_format
	{
		BaseObjectPtr	axisLine;
		BaseObjectPtr	lineFormat;
	};
	std::vector<_axis_line_format> m_AxisLine_Format;

	BaseObjectPtr	m_IFmtRecord;
	BaseObjectPtr	m_Tick;
	BaseObjectPtr	m_FontX;

	BaseObjectPtr	m_AreaFormat;
	BaseObjectPtr	m_GELFRAME;

	std::vector<BaseObjectPtr>	m_arSHAPEPROPS;
	BaseObjectPtr				m_TEXTPROPS;

	bool			m_bCategories = false;	// the axis has categories, and no values or series
	bool			m_bRadar = false;
	bool			m_bRadarLabels = true;	// the names of the categories are shown
	_UINT16			m_nDataFormat = 0;		// the number format of the data, which counts if the axis has none

};

} // namespace XLS

