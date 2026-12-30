/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "ModernShape.h"

#include <algorithm>
#include <cmath>
#include <cwchar>
#include <map>
#include <set>

namespace PPT
{
namespace
{
const double g_unit = 1587.5; // EMU in a unit of old presentations
const wchar_t* const g_fills[] = {L"a:noFill", L"a:solidFill", L"a:gradFill", L"a:blipFill", L"a:pattFill", L"a:grpFill"};

double ToLinear(double c)
{
    return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
}
double FromLinear(double c)
{
    return c <= 0.0031308 ? 12.92 * c : 1.055 * std::pow(c, 1 / 2.4) - 0.055;
}
double Limit(double c)
{
    return (std::min)(1.0, (std::max)(0.0, c));
}
double GetHueChannel(double m1, double m2, double hue)
{
    hue -= std::floor(hue);
    if (hue < 1.0 / 6) return m1 + (m2 - m1) * hue * 6;
    if (hue < 0.5) return m2;
    if (hue < 2.0 / 3) return m1 + (m2 - m1) * (2.0 / 3 - hue) * 6;
    return m1;
}
// name: lumMod, lumOff, satMod or satOff
void ChangeHsl(CModernShape::Color& color, const std::wstring& name, double value)
{
    const double high = (std::max)({color.r, color.g, color.b}), low = (std::min)({color.r, color.g, color.b});
    const double range = high - low;
    double hue = 0, saturation = 0, light = (high + low) / 2;
    if (range > 0)
    {
        saturation = light <= 0.5 ? range / (high + low) : range / (2 - high - low);
        if (color.r == high)
            hue = (color.g - color.b) / range / 6;
        else if (color.g == high)
            hue = (2 + (color.b - color.r) / range) / 6;
        else
            hue = (4 + (color.r - color.g) / range) / 6;
    }
    if (name == L"lumMod") light = Limit(light * value);
    else if (name == L"lumOff") light = Limit(light + value);
    else if (name == L"satMod") saturation *= value;
    else saturation += value;

    const double m2 = light <= 0.5 ? light * (1 + saturation) : light + saturation - light * saturation;
    const double m1 = 2 * light - m2;
    color.r = Limit(GetHueChannel(m1, m2, hue + 1.0 / 3));
    color.g = Limit(GetHueChannel(m1, m2, hue));
    color.b = Limit(GetHueChannel(m1, m2, hue - 1.0 / 3));
}
bool ParseHex(const std::wstring& hex, CModernShape::Color& color)
{
    wchar_t* end = nullptr;
    const unsigned long value = std::wcstoul(hex.c_str(), &end, 16);
    if (hex.length() != 6 || !end || *end)
        return false;
    color.r = (value >> 16 & 0xFF) / 255.0;
    color.g = (value >> 8 & 0xFF) / 255.0;
    color.b = (value & 0xFF) / 255.0;
    return true;
}
bool IsSame(double a, double b, double tolerance)
{
    return std::abs(a - b) <= tolerance;
}
bool IsSame(const CModernShape::Color& a, const CModernShape::Color& b)
{
    // old presentations have bytes
    const double tolerance = 2.1 / 255;
    return IsSame(a.r, b.r, tolerance) && IsSame(a.g, b.g, tolerance) && IsSame(a.b, b.b, tolerance) && IsSame(a.alpha, b.alpha, 0.02);
}
double GetValue(XmlUtils::CXmlNode& node, const std::wstring& name = L"val")
{
    return std::wcstod(node.GetAttribute(name).c_str(), nullptr);
}
bool GetFirst(XmlUtils::CXmlNode& parent, XmlUtils::CXmlNode& child)
{
    std::vector<XmlUtils::CXmlNode> children;
    parent.GetChilds(children);
    if (children.empty())
        return false;
    child = children[0];
    return true;
}
bool GetFillNode(XmlUtils::CXmlNode& parent, XmlUtils::CXmlNode& fill)
{
    for (const wchar_t* name : g_fills)
    {
        if (parent.GetNode(name, fill))
            return true;
    }
    return false;
}
bool HasLineEnd(XmlUtils::CXmlNode& line, const std::wstring& name)
{
    XmlUtils::CXmlNode end;
    if (!line.GetNode(name, end))
        return false;
    const std::wstring type = end.GetAttribute(L"type");
    return !type.empty() && type != L"none";
}
void CollectColors(XmlUtils::CXmlNode& node, std::vector<XmlUtils::CXmlNode>& schemeColors, std::set<std::wstring>& fixedColors)
{
    std::vector<XmlUtils::CXmlNode> children;
    node.GetChilds(children);
    for (XmlUtils::CXmlNode& child : children)
    {
        const std::wstring name = child.GetName();
        if (name == L"a:schemeClr")
            schemeColors.push_back(child);
        else if (name == L"a:srgbClr")
            fixedColors.insert(child.GetAttribute(L"val"));
        else
            CollectColors(child, schemeColors, fixedColors);
    }
}
}

bool CModernShape::Load(const std::wstring& shape, const std::wstring& theme, const std::wstring& colorMap)
{
    XmlUtils::CXmlNode themeNode, elements, properties, style, transform, offset, extent;
    // relations are in another package
    if (shape.empty() || theme.empty() || std::wstring::npos != shape.find(L" r:embed=") || std::wstring::npos != shape.find(L" r:link=") ||
        !m_shape.FromXmlString(shape) || (m_shape.GetName() != L"p:sp" && m_shape.GetName() != L"p:cxnSp") || !m_shape.GetNode(L"p:spPr", properties) ||
        !themeNode.FromXmlString(theme) || !themeNode.GetNode(L"a:themeElements", elements) ||
        !elements.GetNode(L"a:clrScheme", m_colors) || !elements.GetNode(L"a:fmtScheme", m_styles))
        return false;

    // the map comes without the namespace if it was cut out of its part
    const size_t start = colorMap.find(L" bg1="), end = colorMap.find(L'>', start);
    if (std::wstring::npos == start || std::wstring::npos == end || !m_colorMap.FromXmlString(L"<clrMap" + colorMap.substr(start, end + 1 - start)))
        m_colorMap.FromXmlString(L"<clrMap/>");

    std::vector<XmlUtils::CXmlNode> children;
    properties.GetChilds(children);
    for (XmlUtils::CXmlNode& child : children)
    {
        const std::wstring name = child.GetName();
        if (name != L"a:xfrm" && name != L"a:prstGeom" && name != L"a:custGeom")
            m_properties += child.GetXml();
    }
    if (m_shape.GetNode(L"p:style", style))
        m_style = style.GetXml();

    if (properties.GetNode(L"a:xfrm", transform) && transform.GetNode(L"a:off", offset) && transform.GetNode(L"a:ext", extent))
    {
        m_hasPosition = true;
        m_position.x = GetValue(offset, L"x");
        m_position.y = GetValue(offset, L"y");
        m_position.cx = GetValue(extent, L"cx");
        m_position.cy = GetValue(extent, L"cy");
    }
    return true;
}

bool CModernShape::GetColor(XmlUtils::CXmlNode& parent, const Color* placeholder, Color& color)
{
    XmlUtils::CXmlNode node;
    return GetFirst(parent, node) && ReadColor(node, placeholder, color);
}

bool CModernShape::ReadColor(XmlUtils::CXmlNode& node, const Color* placeholder, Color& color)
{
    const std::wstring kind = node.GetName(), value = node.GetAttribute(L"val");
    if (kind == L"a:srgbClr")
    {
        if (!ParseHex(value, color)) return false;
    }
    else if (kind == L"a:sysClr")
    {
        if (!ParseHex(node.GetAttribute(L"lastClr"), color)) return false;
    }
    else if (kind == L"a:scrgbClr")
    {
        color.r = Limit(FromLinear(GetValue(node, L"r") / 100000));
        color.g = Limit(FromLinear(GetValue(node, L"g") / 100000));
        color.b = Limit(FromLinear(GetValue(node, L"b") / 100000));
    }
    else if (kind == L"a:prstClr" && (value == L"black" || value == L"white"))
    {
        color.r = color.g = color.b = value == L"white" ? 1 : 0;
    }
    else if (kind == L"a:schemeClr" && value == L"phClr")
    {
        if (!placeholder) return false;
        color = *placeholder;
    }
    else if (kind == L"a:schemeClr")
    {
        static const std::map<std::wstring, std::wstring> defaults = {{L"tx1", L"dk1"}, {L"bg1", L"lt1"}, {L"tx2", L"dk2"}, {L"bg2", L"lt2"}};
        const auto standard = defaults.find(value);
        const std::wstring slotName = m_colorMap.GetAttribute(value, standard == defaults.end() ? value : standard->second);
        XmlUtils::CXmlNode slot;
        if (!m_colors.GetNode(L"a:" + slotName, slot) || !GetColor(slot, nullptr, color)) return false;
    }
    else
        return false;

    std::vector<XmlUtils::CXmlNode> changes;
    node.GetChilds(changes);
    for (XmlUtils::CXmlNode& change : changes)
    {
        const std::wstring name = XmlUtils::GetNameNoNS(change.GetName());
        const double amount = GetValue(change) / 100000;
        if (name == L"alpha")
            color.alpha = amount;
        else if (name == L"tint" || name == L"shade")
        {
            const double light = name == L"tint" ? 1 - amount : 0;
            for (double* channel : {&color.r, &color.g, &color.b})
                *channel = Limit(FromLinear(ToLinear(*channel) * amount + light));
        }
        else if (name == L"lumMod" || name == L"lumOff" || name == L"satMod" || name == L"satOff")
            ChangeHsl(color, name, amount);
        else
            return false;
    }
    return true;
}

bool CModernShape::GetFill(XmlUtils::CXmlNode& fill, const Color* placeholder, Look& look)
{
    const std::wstring name = fill.GetName();
    look.fillColors.clear();
    if (name == L"a:noFill")
    {
        look.fill = Fill::None;
        return true;
    }
    if (name == L"a:solidFill")
    {
        look.fill = Fill::Solid;
        look.fillColors.resize(1);
        return GetColor(fill, placeholder, look.fillColors[0]);
    }
    XmlUtils::CXmlNode list;
    if (name != L"a:gradFill" || !fill.GetNode(L"a:gsLst", list))
        return false;
    look.fill = Fill::Gradient;
    for (XmlUtils::CXmlNode& stop : list.GetNodes(L"a:gs"))
    {
        Color color;
        if (!GetColor(stop, placeholder, color))
            return false;
        look.fillColors.push_back(color);
    }
    return !look.fillColors.empty();
}

bool CModernShape::GetLine(XmlUtils::CXmlNode& line, const Color* placeholder, Look& look)
{
    XmlUtils::CXmlNode fill, dash;
    if (GetFillNode(line, fill))
    {
        const std::wstring name = fill.GetName();
        if (name != L"a:noFill" && (name != L"a:solidFill" || !GetColor(fill, placeholder, look.lineColor)))
            return false;
        look.line = name != L"a:noFill";
    }
    if (!line.GetAttribute(L"w").empty())
        look.lineWidth = GetValue(line, L"w");
    if (line.GetNode(L"a:prstDash", dash))
        look.dash = dash.GetAttribute(L"val") != L"solid";
    else if (line.GetNode(L"a:custDash", dash))
        look.dash = true;
    look.headEnd = HasLineEnd(line, L"a:headEnd");
    look.tailEnd = HasLineEnd(line, L"a:tailEnd");
    return true;
}

bool CModernShape::GetShadow(XmlUtils::CXmlNode& effects, const Color* placeholder, Look& look)
{
    XmlUtils::CXmlNode shadow;
    look.shadow = look.outerShadow = effects.GetNode(L"a:outerShdw", shadow);
    if (!look.shadow)
    {
        look.shadow = effects.GetNode(L"a:prstShdw", shadow) || effects.GetNode(L"a:innerShdw", shadow);
        return true;
    }
    look.shadowDistance = GetValue(shadow, L"dist");
    return GetColor(shadow, placeholder, look.shadowColor);
}

// list: fillStyleLst, lnStyleLst or effectStyleLst
bool CModernShape::GetThemeStyle(const std::wstring& list, int index, XmlUtils::CXmlNode& node)
{
    XmlUtils::CXmlNode styles;
    std::vector<XmlUtils::CXmlNode> children;
    const bool background = index > 1000 && list == L"fillStyleLst";
    if (!m_styles.GetNode(background ? L"a:bgFillStyleLst" : L"a:" + list, styles))
        return false;
    styles.GetChilds(children);
    const int position = background ? index - 1001 : index - 1;
    if (position < 0 || position >= (int)children.size())
        return false;
    node = children[position];
    return true;
}

bool CModernShape::GetLook(XmlUtils::CXmlNode& properties, XmlUtils::CXmlNode* style, Look& look)
{
    XmlUtils::CXmlNode own, reference, themeStyle, effects;
    Color color;
    look.lineWidth = 9525;

    // index 0: nothing. The color of such a reference isn't used
    const auto findStyle = [&](const std::wstring& name, const std::wstring& list, bool& found)
    {
        found = false;
        if (!style || !style->GetNode(name, reference))
            return true;
        const int index = reference.GetAttributeInt(std::wstring(L"idx"));
        if (0 == index || 1000 == index)
            return true;
        color = Color();
        XmlUtils::CXmlNode any;
        found = GetThemeStyle(list, index, themeStyle);
        return found && (!GetFirst(reference, any) || GetColor(reference, nullptr, color));
    };

    bool found = false;
    if (GetFillNode(properties, own))
    {
        if (!GetFill(own, nullptr, look))
            return false;
    }
    else if (!findStyle(L"a:fillRef", L"fillStyleLst", found) || (found && !GetFill(themeStyle, &color, look)))
        return false;

    if (!findStyle(L"a:lnRef", L"lnStyleLst", found) || (found && !GetLine(themeStyle, &color, look)))
        return false;
    if (properties.GetNode(L"a:ln", own) && !GetLine(own, nullptr, look))
        return false;

    if (properties.GetNode(L"a:effectDag", own))
        return false;
    if (properties.GetNode(L"a:effectLst", own))
        return GetShadow(own, nullptr, look);
    if (!findStyle(L"a:effectRef", L"effectStyleLst", found))
        return false;
    return !found || !themeStyle.GetNode(L"a:effectLst", effects) || GetShadow(effects, &color, look);
}

bool CModernShape::IsSameLook(const std::wstring& oldProperties)
{
    XmlUtils::CXmlNode properties, oldNode, style;
    Look look, old;
    if (!m_shape.GetNode(L"p:spPr", properties) || !GetLook(properties, m_shape.GetNode(L"p:style", style) ? &style : nullptr, look) ||
        !oldNode.FromXmlString(L"<p:spPr xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\" xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\""
                               L" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">" + oldProperties + L"</p:spPr>") ||
        !GetLook(oldNode, nullptr, old))
        return false;

    if (look.fill != old.fill || look.line != old.line || look.shadow != old.shadow)
        return false;
    if (Fill::None != look.fill)
    {
        const Color &first = look.fillColors.front(), &last = look.fillColors.back(), &oldFirst = old.fillColors.front(), &oldLast = old.fillColors.back();
        if (!(IsSame(first, oldFirst) && IsSame(last, oldLast)) && !(IsSame(first, oldLast) && IsSame(last, oldFirst)))
            return false;
    }
    if (look.line && (!IsSame(look.lineColor, old.lineColor) || !IsSame(look.lineWidth, old.lineWidth, 800) ||
                      look.dash != old.dash || look.headEnd != old.headEnd || look.tailEnd != old.tailEnd))
        return false;
    return !look.outerShadow || !old.outerShadow || (IsSame(look.shadowColor, old.shadowColor) && IsSame(look.shadowDistance, old.shadowDistance, g_unit));
}

int CModernShape::Get3D()
{
    XmlUtils::CXmlNode properties, shape3D, style, reference, themeStyle;
    bool found = m_shape.GetNode(L"p:spPr", properties) && properties.GetNode(L"a:sp3d", shape3D);
    if (!found && m_shape.GetNode(L"p:style", style) && style.GetNode(L"a:effectRef", reference) &&
        GetThemeStyle(L"effectStyleLst", reference.GetAttributeInt(std::wstring(L"idx")), themeStyle))
        found = themeStyle.GetNode(L"a:sp3d", shape3D);
    return !found ? -1 : GetValue(shape3D, L"extrusionH") > 0 ? 1 : 0;
}

bool CModernShape::GetPosition(const Rect& oldPosition, Rect& position) const
{
    const double tolerance = 2 * g_unit;
    if (!m_hasPosition || !IsSame(oldPosition.x, m_position.x, tolerance) || !IsSame(oldPosition.y, m_position.y, tolerance) ||
        !IsSame(oldPosition.cx, m_position.cx, tolerance) || !IsSame(oldPosition.cy, m_position.cy, tolerance))
        return false;
    position = m_position;
    return true;
}

std::wstring CModernShape::RestoreTextColors(const std::wstring& text)
{
    XmlUtils::CXmlNode body, style, font;
    std::vector<XmlUtils::CXmlNode> schemeColors;
    std::set<std::wstring> fixedColors;
    if (m_shape.GetNode(L"p:txBody", body))
        CollectColors(body, schemeColors, fixedColors);
    if (m_shape.GetNode(L"p:style", style) && style.GetNode(L"a:fontRef", font))
        CollectColors(font, schemeColors, fixedColors);

    std::vector<std::pair<Color, std::wstring>> colors;
    for (XmlUtils::CXmlNode& node : schemeColors)
    {
        Color color;
        if (ReadColor(node, nullptr, color))
            colors.push_back(std::make_pair(color, node.GetXml()));
    }

    std::wstring result = text;
    const std::wstring start = L"<a:srgbClr val=\"", end = L"\"/>";
    for (size_t pos = result.find(start); std::wstring::npos != pos; pos = result.find(start, pos + 1))
    {
        const std::wstring value = result.substr(pos + start.length(), 6);
        Color color;
        if (0 != result.compare(pos + start.length() + 6, end.length(), end) || fixedColors.count(value) || !ParseHex(value, color))
            continue;
        for (const auto& known : colors)
        {
            if (IsSame(known.first, color))
            {
                result.replace(pos, start.length() + 6 + end.length(), known.second);
                break;
            }
        }
    }
    return result;
}

namespace
{
struct TextRun
{
    size_t length = 0;
    int size = 0;           // 1/100 pt, 0: not known
};
struct TextParagraph
{
    std::vector<TextRun> runs;
    int endSize = 0;
    int lineSpacing = 0;    // 1/1000 %, 0: something else
};
int GetInteger(XmlUtils::CXmlNode& node, const std::wstring& name)
{
    return (int)std::lround(GetValue(node, name));
}
// False if there is something in the text that isn't compared
bool GetParagraphs(XmlUtils::CXmlNode& body, std::vector<TextParagraph>& paragraphs)
{
    std::vector<XmlUtils::CXmlNode> nodes;
    body.GetNodes(L"a:p", nodes);
    for (XmlUtils::CXmlNode& node : nodes)
    {
        TextParagraph paragraph;
        std::vector<XmlUtils::CXmlNode> children;
        node.GetChilds(children);
        for (XmlUtils::CXmlNode& child : children)
        {
            const std::wstring name = child.GetName();
            XmlUtils::CXmlNode properties, text, percent;
            if (L"a:r" == name)
            {
                TextRun run;
                if (child.GetNode(L"a:rPr", properties))
                    run.size = GetInteger(properties, L"sz");
                if (child.GetNode(L"a:t", text))
                    run.length = text.GetText().length();
                paragraph.runs.push_back(run);
            }
            else if (L"a:endParaRPr" == name)
            {
                paragraph.endSize = GetInteger(child, L"sz");
            }
            else if (L"a:pPr" == name)
            {
                if (child.GetNode(L"a:lnSpc", properties) && properties.GetNode(L"a:spcPct", percent))
                    paragraph.lineSpacing = GetInteger(percent, L"val");
            }
            else if (L"a:br" != name)
            {
                return false;
            }
        }
        paragraphs.push_back(paragraph);
    }
    return true;
}
// Small sizes are whole points
bool IsScaled(int size, int original, double scale)
{
    return size > 0 && original > 0 && std::abs(size - original * scale) <= 60;
}
// The size of the runs with these characters, 0 if there is more than one
int GetSize(const TextParagraph& paragraph, size_t start, size_t length)
{
    int size = 0;
    size_t position = 0;
    for (const TextRun& run : paragraph.runs)
    {
        if (position < start + length && start < position + run.length)
        {
            if (0 != size && run.size != size)
                return 0;
            size = run.size;
        }
        position += run.length;
    }
    return size;
}
size_t GetLength(const TextParagraph& paragraph)
{
    size_t length = 0;
    for (const TextRun& run : paragraph.runs)
        length += run.length;
    return length;
}
// Sets the attribute of the next element with this name
bool SetNext(std::wstring& xml, size_t& position, const std::wstring& element, const std::wstring& attribute, int value)
{
    position = xml.find(L"<" + element + L" ", position);
    const std::wstring name = L" " + attribute + L"=\"";
    const size_t start = std::wstring::npos == position ? position : xml.find(name, position);
    if (std::wstring::npos == start || start > xml.find(L'>', position))
        return false;
    const size_t begin = start + name.length();
    xml.replace(begin, xml.find(L'"', begin) - begin, std::to_wstring(value));
    ++position;
    return true;
}
}

std::wstring CModernShape::RestoreAutofit(const std::wstring& text)
{
    XmlUtils::CXmlNode body, properties, autofit, oldText, oldBody;
    if (!m_shape.GetNode(L"p:txBody", body) || !body.GetNode(L"a:bodyPr", properties) || !properties.GetNode(L"a:normAutofit", autofit))
        return text;
    const int scale = autofit.GetAttribute(L"fontScale").empty() ? 100000 : GetInteger(autofit, L"fontScale");
    const int reduction = GetInteger(autofit, L"lnSpcReduction");
    const std::wstring propertiesEnd = L"</a:bodyPr>";
    const size_t end = text.find(propertiesEnd);
    if (scale <= 0 || (100000 == scale && 0 == reduction) || std::wstring::npos == end || L'>' != text[end - 1] ||
        text.find(L'>', text.find(L"<a:bodyPr")) != end - 1) // it has a setting of its own
        return text;

    std::vector<TextParagraph> original, small;
    if (!oldText.FromXmlString(L"<p:sp xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\" xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\""
                               L" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\">" + text.substr(0, text.find(L"</p:txBody>")) + L"</p:txBody></p:sp>") ||
        !oldText.GetNode(L"p:txBody", oldBody) || !GetParagraphs(body, original) || !GetParagraphs(oldBody, small) || original.size() != small.size())
        return text;

    std::wstring result = text;
    size_t paragraph = end;
    for (size_t i = 0; i < small.size(); ++i)
    {
        if (GetLength(small[i]) != GetLength(original[i]))
            return text;
        paragraph = result.find(L"<a:p>", paragraph);
        if (std::wstring::npos == paragraph)
            return text;
        size_t position = paragraph;
        if (0 != original[i].lineSpacing && 0 != reduction)
        {
            const size_t spacing = result.find(L"<a:lnSpc>", paragraph);
            if (std::abs(original[i].lineSpacing - reduction - small[i].lineSpacing) > 1000 || std::wstring::npos == spacing)
                return text;
            position = spacing;
            if (!SetNext(result, position, L"a:spcPct", L"val", original[i].lineSpacing))
                return text;
        }
        size_t start = 0;
        int size = 0;
        for (const TextRun& run : small[i].runs)
        {
            size = GetSize(original[i], start, run.length);
            position = result.find(L"<a:r>", position);
            if (!IsScaled(run.size, size, scale / 100000.) || std::wstring::npos == position || !SetNext(result, position, L"a:rPr", L"sz", size))
                return text;
            start += run.length;
        }
        if (0 != small[i].endSize)
        {
            const int endSize = 0 != original[i].endSize ? original[i].endSize : size;
            if (!IsScaled(small[i].endSize, endSize, scale / 100000.) || !SetNext(result, position, L"a:endParaRPr", L"sz", endSize))
                return text;
        }
        paragraph = position;
    }
    return result.insert(end, L"<a:normAutofit" + (100000 == scale ? std::wstring() : L" fontScale=\"" + std::to_wstring(scale) + L"\"") +
        (0 == reduction ? std::wstring() : L" lnSpcReduction=\"" + std::to_wstring(reduction) + L"\"") + L"/>");
}
}
