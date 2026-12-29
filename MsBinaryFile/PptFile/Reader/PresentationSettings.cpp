/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "PresentationSettings.h"

#include <cstdint>
#include <cstdlib>

namespace PPT
{
namespace
{
const unsigned int g_document = 0x03E9, g_namedShows = 0x0410, g_namedShow = 0x0411, g_namedShowSlides = 0x0412, g_showInfo = 0x0401,
    g_list = 0x07D0, g_slideView = 0x03FA, g_guide = 0x03FB, g_zoom = 0x03FD, g_slideViewInfo = 0x03FE, g_notesTextView = 0x0413,
    g_normalView = 0x0414, g_normalViewAtom = 0x0415, g_printOptions = 0x1770, g_string = 0x0FBA;

unsigned int ReadU16(const unsigned char* p) { return p[0] | (p[1] << 8); }
long ReadI32(const unsigned char* p)
{
    return (int32_t)((uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24));
}

std::wstring ReadText(const unsigned char* p, size_t size)
{
    std::wstring text;
    for (size_t i = 0; i + 1 < size; i += 2)
    {
        unsigned int c = ReadU16(p + i);
        if (!c) break;
        if (sizeof(wchar_t) > 2 && c >= 0xD800 && c < 0xDC00 && i + 3 < size)
        {
            const unsigned int low = ReadU16(p + i + 2);
            if (low >= 0xDC00 && low < 0xE000)
            {
                c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
                i += 2;
            }
        }
        text += (wchar_t)c;
    }
    return text;
}

std::wstring Hex(const unsigned char* rgb)
{
    const wchar_t* digits = L"0123456789ABCDEF";
    std::wstring result;
    for (int i = 0; i < 3; ++i)
    {
        result += digits[rgb[i] >> 4];
        result += digits[rgb[i] & 15];
    }
    return result;
}

std::wstring Attribute(const wchar_t* name, long value)
{
    return std::wstring(L" ") + name + L"=\"" + std::to_wstring(value) + L"\"";
}
}

std::vector<PresentationSettings::Record> PresentationSettings::GetRecords(const unsigned char* data, size_t size)
{
    std::vector<Record> records;
    for (size_t pos = 0; pos + 8 <= size;)
    {
        const size_t length = (uint32_t)ReadI32(data + pos + 4);
        if (length > size - pos - 8)
            break;
        records.push_back({ReadU16(data + pos + 2), ReadU16(data + pos) >> 4, data + pos + 8, length});
        pos += 8 + length;
    }
    return records;
}

void PresentationSettings::ReadZoom(const Record& record, View& view)
{
    if (record.size < 50) return;
    for (int i = 0; i < 4; ++i)
        view.scale[i] = ReadI32(record.data + 4 * i);
    if (view.scale[1] <= 0 || view.scale[3] <= 0 || view.scale[0] <= 0 || view.scale[2] <= 0)
        view.scale[0] = view.scale[1] = view.scale[2] = view.scale[3] = 100;
    view.originX = ReadI32(record.data + 40);
    view.originY = ReadI32(record.data + 44);
    view.varScale = record.data[48] != 0;
    view.exists = true;
}

void PresentationSettings::ReadView(const Record& container, View& view)
{
    for (const Record& record : GetRecords(container.data, container.size))
    {
        if (record.type == g_slideViewInfo && record.size >= 3)
        {
            view.showGuides = record.data[0] != 0;
            view.snapToGrid = record.data[1] != 0;
            view.snapToObjects = record.data[2] != 0;
            view.exists = true;
        }
        else if (record.type == g_zoom)
            ReadZoom(record, view);
        else if (record.type == g_guide && record.size >= 8)
            view.guides.push_back(std::make_pair(ReadI32(record.data) == 0, ReadI32(record.data + 4)));
    }
}

void PresentationSettings::Read(const std::vector<unsigned char>& data)
{
    *this = PresentationSettings();
    if (data.empty()) return;

    for (const Record& record : GetRecords(data.data(), data.size()))
    {
        const unsigned char* p = record.data;
        if (record.type == g_document && record.size >= 40)
        {
            const wchar_t* sizes[] = {L"screen4x3", L"letter", L"A4", L"35mm", L"overhead", L"banner"};
            firstSlideNumber = ReadU16(p + 32);
            const unsigned int type = ReadU16(p + 34);
            if (type < 6) slideSizeType = sizes[type];
            hideTitlePlaceholders = p[37] != 0;
            showComments = p[39] != 0;
        }
        else if (record.type == g_namedShows)
        {
            for (const Record& show : GetRecords(p, record.size))
            {
                if (show.type != g_namedShow) continue;
                NamedShow named;
                for (const Record& child : GetRecords(show.data, show.size))
                {
                    if (child.type == g_string)
                        named.name = ReadText(child.data, child.size);
                    else if (child.type == g_namedShowSlides)
                    {
                        for (size_t i = 0; i + 4 <= child.size; i += 4)
                            named.slides.push_back((uint32_t)ReadI32(child.data + i));
                    }
                }
                namedShows.push_back(named);
            }
        }
    }
    for (const Record& record : GetRecords(data.data(), data.size()))
    {
        const unsigned char* p = record.data;
        if (record.type == g_showInfo && record.size >= 78)
        {
            const unsigned int flags = ReadU16(p + 76);
            const unsigned int start = ReadU16(p + 8), end = ReadU16(p + 10);
            const std::wstring name = ReadText(p + 12, 64);

            m_show = L"<p:showPr";
            if (flags & 0x80) m_show += L" loop=\"1\"";
            m_show += (flags & 0x40) ? L" showNarration=\"0\"" : L" showNarration=\"1\"";
            if (flags & 0x02) m_show += L" showAnimation=\"0\"";
            if (!(flags & 0x01)) m_show += L" useTimings=\"0\"";
            m_show += L">";

            if (flags & 0x20)
            {
                const long restart = ReadI32(p + 4);
                m_show += L"<p:kiosk" + (restart > 0 ? Attribute(L"restart", restart) : L"") + L"/>";
            }
            else if (flags & 0x10)
                m_show += (flags & 0x100) ? L"<p:browse showScrollbar=\"0\"/>" : L"<p:browse/>";
            else
                m_show += L"<p:present/>";

            size_t named = 0;
            while (named < namedShows.size() && namedShows[named].name != name) ++named;

            if ((flags & 0x04) && start > 0 && end > 0)
                m_show += L"<p:sldRg" + Attribute(L"st", start) + Attribute(L"end", end) + L"/>";
            else if (!(flags & 0x04) && (flags & 0x08) && named < namedShows.size())
                m_show += L"<p:custShow" + Attribute(L"id", (long)named) + L"/>";
            else
                m_show += L"<p:sldAll/>";

            const wchar_t* colors[] = {L"bg1", L"tx1", L"bg2", L"tx2", L"accent1", L"accent2", L"hlink", L"folHlink"};
            if (p[3] == 0xFE)
                m_show += L"<p:penClr><a:srgbClr val=\"" + Hex(p) + L"\"/></p:penClr>";
            else if (p[3] < 8)
                m_show += std::wstring(L"<p:penClr><a:schemeClr val=\"") + colors[p[3]] + L"\"/></p:penClr>";
            m_show += L"</p:showPr>";
        }
        else if (record.type == g_printOptions && record.size >= 5)
        {
            const wchar_t* what[] = {L"slides", L"slides", L"handouts2", L"handouts3", L"handouts6", L"notes", L"outline", L"handouts4", L"handouts9", L"handouts1"};
            const wchar_t* color[] = {L"bw", L"gray", L"clr"};
            m_print = L"<p:prnPr";
            if (p[0] < 10) m_print += std::wstring(L" prnWhat=\"") + what[p[0]] + L"\"";
            if (p[1] < 3) m_print += std::wstring(L" clrMode=\"") + color[p[1]] + L"\"";
            m_print += p[2] ? L" hiddenSlides=\"1\"" : L" hiddenSlides=\"0\"";
            if (p[3]) m_print += L" scaleToFitPaper=\"1\"";
            if (p[4]) m_print += L" frameSlides=\"1\"";
            m_print += L"/>";
        }
        else if (record.type == g_list)
        {
            for (const Record& child : GetRecords(p, record.size))
            {
                if (child.type == g_slideView)
                    ReadView(child, child.instance == 0 ? m_slides : m_notes);
                else if (child.type == g_notesTextView)
                {
                    for (const Record& zoom : GetRecords(child.data, child.size))
                        if (zoom.type == g_zoom) ReadZoom(zoom, m_notesText);
                }
                else if (child.type == g_normalView)
                {
                    for (const Record& atom : GetRecords(child.data, child.size))
                    {
                        if (atom.type != g_normalViewAtom || atom.size < 16) continue;
                        const long left = ReadI32(atom.data + 4), top = ReadI32(atom.data + 12);
                        if (!left || !top) continue;
                        m_left = (long)(ReadI32(atom.data) * 100000. / left);
                        m_top = (long)(ReadI32(atom.data + 8) * 100000. / top);
                        m_hasNormalView = std::labs(m_left) <= 100000 && std::labs(m_top) <= 100000;
                    }
                }
            }
        }
    }
}

std::wstring PresentationSettings::GetScale(const View& view)
{
    return L"<p:scale><a:sx" + Attribute(L"n", view.scale[0]) + Attribute(L"d", view.scale[1]) + L"/><a:sy" + Attribute(L"n", view.scale[2]) +
           Attribute(L"d", view.scale[3]) + L"/></p:scale><p:origin" + Attribute(L"x", view.originX) + Attribute(L"y", view.originY) + L"/>";
}

std::wstring PresentationSettings::GetCommonView(const View& view)
{
    std::wstring result = L"<p:cSldViewPr";
    if (!view.snapToGrid) result += L" snapToGrid=\"0\"";
    if (view.snapToObjects) result += L" snapToObjects=\"1\"";
    if (view.showGuides) result += L" showGuides=\"1\"";
    result += std::wstring(L"><p:cViewPr") + (view.varScale ? L" varScale=\"1\"" : L"") + L">" + GetScale(view) + L"</p:cViewPr><p:guideLst>";
    for (const auto& guide : view.guides)
        result += std::wstring(L"<p:guide") + (guide.first ? L" orient=\"horz\"" : L"") + Attribute(L"pos", guide.second) + L"/>";
    return result + L"</p:guideLst></p:cSldViewPr>";
}

std::wstring PresentationSettings::GetViewProperties(long gridX, long gridY) const
{
    std::wstring result = L"<p:viewPr xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\"";
    if (!showComments) result += L" showComments=\"0\"";
    result += L"><p:normalViewPr>";
    if (m_hasNormalView)
    {
        result += L"<p:restoredLeft" + Attribute(L"sz", std::labs(m_left)) + (m_left > 0 ? L" autoAdjust=\"0\"" : L"") + L"/>";
        result += L"<p:restoredTop" + Attribute(L"sz", std::labs(m_top)) + (m_top > 0 ? L" autoAdjust=\"0\"" : L"") + L"/>";
    }
    else
        result += L"<p:restoredLeft sz=\"15620\"/><p:restoredTop sz=\"94660\"/>";
    result += L"</p:normalViewPr><p:slideViewPr>" + GetCommonView(m_slides) + L"</p:slideViewPr>";

    View notesText = m_notesText;
    if (!notesText.exists)
        notesText.scale[0] = notesText.scale[1] = notesText.scale[2] = notesText.scale[3] = 1;
    result += L"<p:notesTextViewPr><p:cViewPr>" + GetScale(notesText) + L"</p:cViewPr></p:notesTextViewPr>";
    if (m_notes.exists)
        result += L"<p:notesViewPr>" + GetCommonView(m_notes) + L"</p:notesViewPr>";
    result += L"<p:gridSpacing" + Attribute(L"cx", gridX > 0 ? gridX : 72008) + Attribute(L"cy", gridY > 0 ? gridY : 72008) + L"/></p:viewPr>";
    return result;
}

std::wstring PresentationSettings::GetShowProperties() const
{
    return m_print + m_show;
}

std::wstring PresentationSettings::GetGuideExtension() const
{
    if (m_slides.guides.empty()) return L"";

    std::wstring result = L"<p:ext uri=\"{EFAFB233-063F-42B5-8137-9DF3F51BA10A}\"><p15:sldGuideLst xmlns:p15=\"http://schemas.microsoft.com/office/powerpoint/2012/main\">";
    int id = 0;
    for (const auto& guide : m_slides.guides)
        result += L"<p15:guide" + Attribute(L"id", ++id) + (guide.first ? L" orient=\"horz\"" : L"") + Attribute(L"pos", guide.second) +
                  L"><p15:clr><a:srgbClr val=\"A4A3A4\"/></p15:clr></p15:guide>";
    return result + L"</p15:sldGuideLst></p:ext>";
}
}
