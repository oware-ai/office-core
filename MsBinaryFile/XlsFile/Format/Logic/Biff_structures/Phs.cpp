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

#include "Phs.h"
#include "../GlobalWorkbookInfo.h"
#include "../Biff_records/Font.h"

#include "../../../../Common/Utils/simple_xml_writer.h"

namespace XLS
{


BiffStructurePtr Phs::clone()
{
	return BiffStructurePtr(new Phs(*this));
}

void Phs::load(CFRecord& record)
{
	record >> ifnt;
	record.loadAnyData(data);
}

void Phs::save(CFRecord& record)
{
    record << ifnt;
    record.storeAnyData(data);
}

int Phs::registerFont(GlobalWorkbookInfo& info) const
{
	Font* font = dynamic_cast<Font*>(info.GetFont(ifnt).get());
	if (!font) return -1;

	FontInfo font_info;
	font->set(font_info);
	return info.RegisterFontId(font_info);
}

void Phs::serialize(std::wostream & stream, int fontId) const
{
	if (fontId < 0) return;

	static const wchar_t* types[] = {L"halfwidthKatakana", L"fullwidthKatakana", L"Hiragana", L"noConversion"};
	static const wchar_t* alignments[] = {L"noControl", L"left", L"center", L"distributed"};

	CP_XML_WRITER(stream)
	{
		CP_XML_NODE(L"phoneticPr")
		{
			CP_XML_ATTR(L"fontId", fontId);
			CP_XML_ATTR(L"type", types[data.phType]);
			CP_XML_ATTR(L"alignment", alignments[data.alcH]);
		}
	}
}


} // namespace XLS
