/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "RoundTripPart.h"
#include "RoundTripExtractor.h"
#include "../../../DesktopEditor/common/File.h"
#include "../../../DesktopEditor/xml/include/xmlutils.h"

#include <cwchar>

namespace PPT
{
namespace
{
const wchar_t* const g_relAttributes[] = {L" r:embed=\"", L" r:link=\"", L" r:id=\"", L" r:pict=\""};

bool ReadXml(const std::wstring& path, std::wstring& xml)
{
    if (path.empty() || !NSFile::CFileBinary::ReadAllTextUtf8(path, xml))
        return false;

    const size_t start = xml.find(L"<?xml");
    if (start != std::wstring::npos)
    {
        const size_t end = xml.find(L"?>", start);
        if (end == std::wstring::npos)
            return false;
        xml = xml.substr(end + 2);
    }
    const size_t first = xml.find(L'<');
    if (first == std::wstring::npos)
        return false;
    xml = xml.substr(first);
    return true;
}

// the next relation id of the XML from pos on
bool NextRelation(const std::wstring& xml, size_t& pos, size_t& length)
{
    size_t found = std::wstring::npos;
    for (const wchar_t* attribute : g_relAttributes)
    {
        const size_t p = xml.find(attribute, pos);
        if (p != std::wstring::npos && (found == std::wstring::npos || p + std::wcslen(attribute) < found))
            found = p + std::wcslen(attribute);
    }
    if (found == std::wstring::npos)
        return false;

    const size_t end = xml.find(L'"', found);
    if (end == std::wstring::npos)
        return false;
    pos = found;
    length = end - found;
    return true;
}

long GetColor(XmlUtils::CXmlNode& slot)
{
    XmlUtils::CXmlNode color;
    std::wstring value;
    if (slot.GetNode(L"a:srgbClr", color))
        value = color.GetAttribute(L"val");
    else if (slot.GetNode(L"a:sysClr", color))
        value = color.GetAttribute(L"lastClr");
    if (value.length() != 6)
        return -1;

    wchar_t* end = nullptr;
    const long rgb = std::wcstol(value.c_str(), &end, 16);
    return (end && !*end) ? rgb : -1;
}

int GetBool(const std::wstring& value)
{
    if (value.empty()) return -1;
    return (value == L"1" || value == L"true") ? 1 : 0;
}

void ReadShapes(XmlUtils::CXmlNode& tree, const std::function<void(XmlUtils::CXmlNode&, XmlUtils::CXmlNode&)>& read)
{
    // element and the element with its common properties
    const std::pair<const wchar_t*, const wchar_t*> kinds[] = {{L"p:sp", L"p:nvSpPr"}, {L"p:pic", L"p:nvPicPr"},
        {L"p:graphicFrame", L"p:nvGraphicFramePr"}, {L"p:cxnSp", L"p:nvCxnSpPr"}, {L"p:grpSp", L"p:nvGrpSpPr"}};
    for (const auto& kind : kinds)
    {
        std::vector<XmlUtils::CXmlNode> shapes;
        if (!tree.GetNodes(kind.first, shapes))
            continue;
        for (XmlUtils::CXmlNode& shape : shapes)
        {
            XmlUtils::CXmlNode properties;
            if (shape.GetNode(kind.second, properties))
                read(shape, properties);
        }
    }
}

bool GetShapeTree(const std::wstring& layoutXml, XmlUtils::CXmlNode& layout, XmlUtils::CXmlNode& tree)
{
    XmlUtils::CXmlNode common;
    return layout.FromXmlString(layoutXml) && layout.GetNode(L"p:cSld", common) && common.GetNode(L"p:spTree", tree);
}
}

bool RoundTripPart::Load(const CUnknownRoundTrip* pRecord, const std::wstring& tempPath, const std::vector<std::wstring>& partPath)
{
    clear();
    if (!pRecord || partPath.empty() || !pRecord->data.first || pRecord->data.second <= 0)
        return false;

    std::wstring folder;
    for (size_t i = 0; i + 1 < partPath.size(); ++i)
        folder += partPath[i] + FILE_SEPARATOR_STR;

    RoundTripExtractor extractor(pRecord, tempPath);
    if (extractor.hasError())
        return false;

    std::wstring content;
    if (!ReadXml(extractor.getOneFile(folder + partPath.back()), content))
        return false;

    std::map<std::wstring, std::wstring> found;
    std::wstring rels;
    if (ReadXml(extractor.getOneFile(folder + L"_rels" + FILE_SEPARATOR_STR + partPath.back() + L".rels"), rels))
    {
        XmlUtils::CXmlNode root;
        std::vector<XmlUtils::CXmlNode> relations;
        if (!root.FromXmlString(rels))
            return false;
        root.GetNodes(L"Relationship", relations);

        for (XmlUtils::CXmlNode& relation : relations)
        {
            const std::wstring type = relation.GetAttribute(L"Type");
            const std::wstring image = L"/image";
            if (type.length() < image.length() || type.compare(type.length() - image.length(), image.length(), image) != 0)
                continue;
            if (relation.GetAttribute(L"TargetMode") == L"External")
                continue;

            // resolve the target inside of the package
            std::vector<std::wstring> path(partPath.begin(), partPath.end() - 1);
            std::wstring target = relation.GetAttribute(L"Target");
            if (!target.empty() && target[0] == L'/')
                path.clear();

            bool inside = true;
            for (size_t pos = 0; pos <= target.length(); )
            {
                size_t next = target.find_first_of(L"/\\", pos);
                if (next == std::wstring::npos)
                    next = target.length();
                const std::wstring name = target.substr(pos, next - pos);
                pos = next + 1;

                if (name.empty() || name == L".")
                    continue;
                if (name != L"..")
                    path.push_back(name);
                else if (!path.empty())
                    path.pop_back();
                else
                    inside = false;
            }
            if (!inside || path.empty())
                continue;

            std::wstring shortPath;
            for (size_t i = 0; i < path.size(); ++i)
                shortPath += (i ? std::wstring(FILE_SEPARATOR_STR) : L"") + path[i];

            const std::wstring file = extractor.getOneFile(shortPath);
            if (!file.empty())
                found[relation.GetAttribute(L"Id")] = file;
        }
    }

    for (size_t pos = 0, length = 0; NextRelation(content, pos, length); pos += length)
    {
        const std::wstring id = content.substr(pos, length);
        if (!id.empty() && found.find(id) == found.end())
            return false;
    }
    xml = content;
    images = found;
    return true;
}

std::wstring RoundTripPart::GetXml(const std::function<std::wstring(const std::wstring&)>& writeImage) const
{
    std::wstring result;
    std::map<std::wstring, std::wstring> newIds;
    size_t done = 0;

    for (size_t pos = 0, length = 0; NextRelation(xml, pos, length); pos += length)
    {
        const std::wstring id = xml.substr(pos, length);
        const auto image = images.find(id);
        if (image == images.end())
            continue;

        auto newId = newIds.find(id);
        if (newId == newIds.end())
            newId = newIds.insert(std::make_pair(id, writeImage(image->second))).first;

        result += xml.substr(done, pos - done) + newId->second;
        done = pos + length;
    }
    return result + xml.substr(done);
}

std::vector<long> RoundTrip::GetThemeColors(const std::wstring& themeXml, const std::wstring& clrMap)
{
    std::vector<long> result(8, -1);

    XmlUtils::CXmlNode theme, elements, scheme, map;
    if (!theme.FromXmlString(themeXml) || !theme.GetNode(L"a:themeElements", elements) || !elements.GetNode(L"a:clrScheme", scheme))
        return result;

    // the map comes without the namespace if it was cut out of its part
    const size_t start = clrMap.find(L" bg1=");
    const bool hasMap = start != std::wstring::npos &&
                        map.FromXmlString(L"<clrMap" + clrMap.substr(start, clrMap.find(L'>', start) == std::wstring::npos ?
                                                                     std::wstring::npos : clrMap.find(L'>', start) + 1 - start));

    const std::pair<const wchar_t*, const wchar_t*> names[] = {{L"bg1", L"lt1"}, {L"tx1", L"dk1"}, {L"bg2", L"lt2"}, {L"tx2", L"dk2"},
        {L"accent1", L"accent1"}, {L"accent2", L"accent2"}, {L"hlink", L"hlink"}, {L"folHlink", L"folHlink"}};
    for (size_t i = 0; i < result.size(); ++i)
    {
        const std::wstring slotName = hasMap ? map.GetAttribute(names[i].first, names[i].second) : std::wstring(names[i].second);
        XmlUtils::CXmlNode slot;
        if (scheme.GetNode(L"a:" + slotName, slot))
            result[i] = GetColor(slot);
    }
    return result;
}

bool RoundTrip::GetThemeFonts(const std::wstring& themeXml, std::wstring& major, std::wstring& minor)
{
    XmlUtils::CXmlNode theme, elements, scheme, font, latin;
    if (!theme.FromXmlString(themeXml) || !theme.GetNode(L"a:themeElements", elements) || !elements.GetNode(L"a:fontScheme", scheme))
        return false;

    if (scheme.GetNode(L"a:majorFont", font) && font.GetNode(L"a:latin", latin))
        major = latin.GetAttribute(L"typeface");
    if (scheme.GetNode(L"a:minorFont", font) && font.GetNode(L"a:latin", latin))
        minor = latin.GetAttribute(L"typeface");
    return !major.empty() && !minor.empty();
}

std::map<int, RoundTrip::TextLevel> RoundTrip::GetTextLevels(const std::wstring& stylesXml, const std::wstring& style)
{
    std::map<int, TextLevel> result;

    XmlUtils::CXmlNode styles, node;
    if (!styles.FromXmlString(stylesXml) || !styles.GetNode(L"p:" + style, node))
        return result;

    for (int i = 0; i < 9; ++i)
    {
        XmlUtils::CXmlNode level, run, latin, fill, color, bullet;
        if (!node.GetNode(L"a:lvl" + std::to_wstring(i + 1) + L"pPr", level) || !level.GetNode(L"a:defRPr", run))
            continue;

        TextLevel text;
        text.size = run.GetAttributeInt(std::wstring(L"sz")) / 100.;
        text.bold = GetBool(run.GetAttribute(L"b"));
        text.italic = GetBool(run.GetAttribute(L"i"));
        if (run.GetNode(L"a:latin", latin))
            text.font = latin.GetAttribute(L"typeface");
        text.align = level.GetAttribute(L"algn");
        text.noBullet = level.GetNode(L"a:buNone", bullet);
        if (level.GetNode(L"a:buChar", bullet))
            text.bullet = bullet.GetAttribute(L"char");
        if (run.GetNode(L"a:solidFill", fill) && (fill.GetNode(L"a:schemeClr", color) || fill.GetNode(L"a:srgbClr", color)))
        {
            std::vector<XmlUtils::CXmlNode> transforms;
            if (!color.GetNodes(L"*", transforms) || transforms.empty())
                text.color = color.GetAttribute(L"val");
        }
        result[i] = text;
    }
    return result;
}

std::wstring RoundTrip::GetMasterType(const std::wstring& type)
{
    if (type == L"title" || type == L"ctrTitle")
        return L"title";
    if (type == L"dt" || type == L"ftr" || type == L"sldNum" || type == L"hdr")
        return type;
    return L"body";
}

std::map<unsigned int, RoundTripPlaceholder> RoundTrip::GetPlaceholders(const std::wstring& layoutXml)
{
    std::map<unsigned int, RoundTripPlaceholder> result;

    XmlUtils::CXmlNode layout, tree;
    if (!GetShapeTree(layoutXml, layout, tree))
        return result;

    ReadShapes(tree, [&result](XmlUtils::CXmlNode& shape, XmlUtils::CXmlNode& properties)
    {
        XmlUtils::CXmlNode common, other, ph;
        if (!properties.GetNode(L"p:cNvPr", common) || !properties.GetNode(L"p:nvPr", other) || !other.GetNode(L"p:ph", ph))
            return;

        RoundTripPlaceholder placeholder;
        placeholder.type = ph.GetAttribute(L"type");
        placeholder.ph = L"<p:ph";
        for (const wchar_t* name : {L"type", L"orient", L"sz", L"idx"})
        {
            const std::wstring value = ph.GetAttribute(name);
            if (!value.empty())
                placeholder.ph += std::wstring(L" ") + name + L"=\"" + value + L"\"";
        }
        placeholder.ph += L"/>";

        XmlUtils::CXmlNode shapeProperties, transform, offset, extent;
        if (shape.GetNode(L"p:spPr", shapeProperties))
        {
            if (shapeProperties.GetNode(L"a:xfrm", transform) && transform.GetNode(L"a:off", offset) && transform.GetNode(L"a:ext", extent))
            {
                placeholder.hasTransform = true;
                placeholder.hasPosition = transform.GetAttributeInt(std::wstring(L"rot")) == 0 &&
                                          GetBool(transform.GetAttribute(L"flipH")) != 1 && GetBool(transform.GetAttribute(L"flipV")) != 1;
                placeholder.x = offset.GetAttributeInt(std::wstring(L"x"));
                placeholder.y = offset.GetAttributeInt(std::wstring(L"y"));
                placeholder.cx = extent.GetAttributeInt(std::wstring(L"cx"));
                placeholder.cy = extent.GetAttributeInt(std::wstring(L"cy"));
            }
        }
        result[(unsigned int)std::wcstoul(common.GetAttribute(L"id").c_str(), nullptr, 10)] = placeholder;
    });
    return result;
}

std::vector<std::wstring> RoundTrip::GetShapeNames(const std::wstring& layoutXml)
{
    std::vector<std::wstring> result;

    XmlUtils::CXmlNode layout, tree;
    if (!GetShapeTree(layoutXml, layout, tree))
        return result;

    ReadShapes(tree, [&result](XmlUtils::CXmlNode&, XmlUtils::CXmlNode& properties)
    {
        XmlUtils::CXmlNode common, other, ph;
        if (properties.GetNode(L"p:nvPr", other) && other.GetNode(L"p:ph", ph))
            return;
        if (properties.GetNode(L"p:cNvPr", common))
            result.push_back(common.GetAttribute(L"name"));
    });
    return result;
}
}
