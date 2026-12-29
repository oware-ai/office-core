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

#include <map>
#include <string>
#include <vector>

#include "../CompositeObject.h"

namespace XLS
{


// Logical representation of CRTMLFRT union of records 
class CRTMLFRT: public CompositeObject
{
	BASE_OBJECT_DEFINE_CLASS_NAME(CRTMLFRT)
public:
	CRTMLFRT();
	~CRTMLFRT();

	BaseObjectPtr clone();

	virtual const bool loadContent(BinProcessor& proc);

	static const ElementType	type = typeCRTMLFRT;

	BaseObjectPtr m_CrtMlFrt;

	// The settings Excel 97 has no record for, by the tag of [MS-XLS] XmlTkHeader
	enum Setting
	{
		settingLogBase			= 0x00,
		settingStyle			= 0x03,
		settingMarker			= 0x22,
		settingNoMultiLevel		= 0x2E,
		settingOverlay			= 0x2F,
		settingBackWall			= 0x35,
		settingFloor			= 0x36,
		settingPerspective		= 0x4D,
		settingRotationX		= 0x4E,
		settingRotationY		= 0x4F,
		settingNoRightAngle		= 0x50,
		settingLabelInterval	= 0x51,
		settingMarkInterval		= 0x52,
		settingMajorUnit		= 0x53,
		settingMinorUnit		= 0x54,
		settingMax				= 0x55,
		settingMin				= 0x56,
		settingLabelsOverMax	= 0x5B,
		settingBaseTimeUnit		= 0x5F,
		settingFormatCode		= 0x64,
		settingHeight			= 0x65,
		settingBlanks			= 0x66,
		settingMajorTimeUnit	= 0x6A,
		settingMinorTimeUnit	= 0x6B,
		settingSideWall			= 0x1E,	// a package with the DrawingML of the side wall
		settingLanguage			= 0x76
	};
	std::map<_UINT16, double>		m_mapNumbers;
	std::map<_UINT16, std::wstring>	m_mapStrings;
	std::map<_UINT16, std::string>	m_mapStreams;

	// Several records can follow each other; the object of the first one that has the setting counts
	static bool GetNumber(const std::vector<BaseObjectPtr>& arRecords, Setting eSetting, double& dValue);
	static bool GetString(const std::vector<BaseObjectPtr>& arRecords, Setting eSetting, std::wstring& sValue);
	static bool GetStream(const std::vector<BaseObjectPtr>& arRecords, Setting eSetting, std::string& sValue);

private:
	void ReadChain(const std::string& sChain);
};

} // namespace XLS

