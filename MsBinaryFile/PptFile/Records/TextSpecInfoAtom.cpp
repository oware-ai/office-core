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
#include <algorithm>
#include "TextSpecInfoAtom.h"

using namespace PPT;

CRecordTextSpecInfoAtom::CRecordTextSpecInfoAtom()
{
    m_lCount = 0;
    m_lOffsetInStream = 0;
}

CRecordTextSpecInfoAtom::~CRecordTextSpecInfoAtom()
{
    m_lCount = 0;
}

void CRecordTextSpecInfoAtom::ReadFromStream(SRecordHeader &oHeader, POLE::Stream *pStream)
{
    m_oHeader = oHeader;
    StreamUtils::StreamPosition(m_lOffsetInStream, pStream);

    while (true)
    {
        PPT::CTextSIRun elm;
        m_arrSIs.push_back(elm);

        NSStreamReader::Read(pStream, m_arrSIs.back());

        long sz = (long)(pStream->tell() - m_lOffsetInStream);

        if (sz >= (long)m_oHeader.RecLen)
            break;
    }

    // just in case...
    // here when the text is first different (i.e. for example - placeholder in the master) -
    // then we have set m_lCount incorrectly... we ignore m_lCount .. take as many si structures as specified
    StreamUtils::StreamSeek(m_lOffsetInStream + m_oHeader.RecLen, pStream);
}

void CRecordTextSpecInfoAtom::ApplyProperties(CTextAttributesEx *pText)
{
    size_t ind = 0;
    size_t used = 0; // characters of the current item

    for (CParagraph& paragraph : pText->m_arParagraphs)
    {
        std::vector<CSpan> arSpans;
        for (const CSpan& span : paragraph.m_arSpans)
        {
            if (span.m_strText.empty())
            {
                arSpans.push_back(span);
                continue;
            }
            // the language may change inside a span
            size_t pos = 0;
            while (pos < span.m_strText.length())
            {
                while (ind < m_arrSIs.size() && used >= m_arrSIs[ind].lCount)
                {
                    ++ind;
                    used = 0;
                }
                CSpan part = span;
                size_t length = span.m_strText.length() - pos;
                if (ind < m_arrSIs.size())
                {
                    length = (std::min)(length, (size_t)m_arrSIs[ind].lCount - used);
                    used += length;
                    if (m_arrSIs[ind].bLang)
                        part.m_oRun.Language = m_arrSIs[ind].Lang;
                }
                part.m_strText = span.m_strText.substr(pos, length);

                const bool bSame = pos > 0 && arSpans.back().m_oRun.Language.is_init() == part.m_oRun.Language.is_init() &&
                        (!part.m_oRun.Language.is_init() || arSpans.back().m_oRun.Language.get() == part.m_oRun.Language.get());
                if (bSame)	arSpans.back().m_strText += part.m_strText;
                else		arSpans.push_back(part);
                pos += length;
            }
        }
        paragraph.m_arSpans = arSpans;
    }
}
