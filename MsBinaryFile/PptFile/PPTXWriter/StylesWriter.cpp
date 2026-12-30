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
#include "StylesWriter.h"
#include "../../../DesktopEditor/xml/include/xmlutils.h"
#include "../../../OOXML/Base/Unit.h"

void CStylesWriter::ConvertStyles(PPT::CTextStyles &oStyles, PPT::CStringWriter &oWriter, int nCount)
{
    for (int i = 0; i < nCount; ++i)
    {
        if (oStyles.m_pLevels[i].is_init())
            ConvertStyleLevel(oStyles.m_pLevels[i].get(), oWriter, i);
    }
}

std::wstring CStylesWriter::ConvertStyleLevel(PPT::CTextStyleLevel &oLevel, const int &nLevel)
{
    PPT::CStringWriter oWriter;
    ConvertStyleLevel(oLevel, oWriter, nLevel);
    return oWriter.GetData();
}

std::wstring CStylesWriter::ConvertStyles(PPT::CTextStyles &oStyles, int nCount)
{
    PPT::CStringWriter oWriter;
    ConvertStyles(oStyles, oWriter, nCount);
    return oWriter.GetData();
}

std::wstring CStylesWriter::CompleteDefaultStyles(const std::wstring& strStyles, const std::wstring& strLanguage)
{
    std::wstring strResult = strStyles;
    // The colors of the text follow the master, those of the theme don't
    const std::pair<const wchar_t*, const wchar_t*> arColors[] = {{L"dk1", L"tx1"}, {L"lt1", L"bg1"}, {L"dk2", L"tx2"}, {L"lt2", L"bg2"}};
    for (const auto& oColor : arColors)
        XmlUtils::replace_all(strResult, std::wstring(L"<a:schemeClr val=\"") + oColor.first + L"\"", std::wstring(L"<a:schemeClr val=\"") + oColor.second + L"\"");

    // Old presentations have five levels, the others are empty or only have a size
    for (int nLevel = 6; nLevel <= 9; ++nLevel)
    {
        const std::wstring strName = L"a:lvl" + std::to_wstring(nLevel) + L"pPr", strEnd = L"</" + strName + L">";
        const size_t nStart = strResult.find(L"<" + strName + L">"), nEnd = strResult.find(strEnd, nStart);
        if (std::wstring::npos != nStart && std::wstring::npos != nEnd)
            strResult.erase(nStart, nEnd + strEnd.length() - nStart);
    }

    const std::wstring strRunStart = L"<a:defRPr", strRunEnd = L"</a:defRPr>";
    std::wstring strRun = L"<a:defRPr kern=\"1200\"></a:defRPr>";
    for (size_t nPos = strResult.find(strRunStart); std::wstring::npos != nPos; nPos = strResult.find(strRunStart, nPos + 1))
    {
        const size_t nTag = strResult.find(L'>', nPos), nEnd = strResult.find(strRunEnd, nPos);
        if (std::wstring::npos == nTag || std::wstring::npos == nEnd || nEnd < nTag)
            break;
        // order: fill, latin, ea, cs
        if (std::wstring::npos == strResult.substr(nPos, nEnd - nPos).find(L"<a:cs "))
            strResult.insert(nEnd, L"<a:cs typeface=\"+mn-cs\"/>");
        if (std::wstring::npos == strResult.substr(nPos, nEnd - nPos).find(L"<a:ea "))
        {
            const size_t nCs = strResult.find(L"<a:cs ", nPos);
            strResult.insert(nCs, L"<a:ea typeface=\"+mn-ea\"/>");
        }
        if (std::wstring::npos == strResult.substr(nPos, nTag - nPos).find(L" kern="))
            strResult.insert(nPos + strRunStart.length(), L" kern=\"1200\"");
        strRun = strResult.substr(nPos, strResult.find(strRunEnd, nPos) + strRunEnd.length() - nPos);
    }
    for (int nLevel = 6; nLevel <= 9; ++nLevel)
    {
        const std::wstring strName = L"a:lvl" + std::to_wstring(nLevel) + L"pPr";
        if (std::wstring::npos == strResult.find(L"<" + strName))
        {
            strResult += L"<" + strName + L" marL=\"" + std::to_wstring((nLevel - 1) * 457200) +
                L"\" algn=\"l\" defTabSz=\"914400\" rtl=\"0\" eaLnBrk=\"1\" latinLnBrk=\"0\" hangingPunct=\"1\">" + strRun + L"</" + strName + L">";
        }
    }
    if (strLanguage.empty())
        return strResult;
    return L"<a:defPPr><a:defRPr lang=\"" + XmlUtils::EncodeXmlString(strLanguage) + L"\"/></a:defPPr>" + strResult;
}

std::wstring CStylesWriter::GetTextAnchor(const WORD &value)
{
    if (0 == value)			return L"t";
    if (1 == value)			return L"ctr";
    if (2 == value)			return L"b";
    return L"t";
}

std::wstring CStylesWriter::GetTextAlign(const WORD &value)
{
    if (0 == value)			return L"l";
    if (1 == value)			return L"ctr";
    if (2 == value)			return L"r";
    if (3 == value)			return L"just";
    if (4 == value)			return L"dist";
    if (5 == value)			return L"thaiDist";
    if (6 == value)			return L"justLow";
    return L"l";
}

std::wstring CStylesWriter::GetColorInScheme(const LONG &lIndex)
{
    switch (lIndex)
    {
    case 0:	 return L"phClr";
    case 1:	 return L"bg1";
    case 2:	 return L"tx1";
    case 3:	 return L"bg2";
    case 4:	 return L"tx2";
    case 5:	 return L"accent1";
    case 6:	 return L"accent2";
    case 7:	 return L"accent3";
    case 8:	 return L"accent4";
    case 9:	 return L"accent5";
    case 10: return L"accent6";
    case 11: return L"hlink";
    case 12: return L"folHlink";
    case 13: return L"lt1";
    case 14: return L"dk1";
    case 15: return L"lt2";
    case 16: return L"dk2";
        break;
    default:
        break;
    };
    return L"none";
}

std::wstring CStylesWriter::GetFontAlign(const WORD &value)
{
    if (0 == value)			return L"base";
    if (1 == value)			return L"t";
    if (2 == value)			return L"ctr";
    if (3 == value)			return L"b";
    return L"auto";
}
