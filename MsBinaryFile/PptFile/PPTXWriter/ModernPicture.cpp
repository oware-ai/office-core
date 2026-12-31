/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "ModernPicture.h"
#include "ImageManager.h"
#include "../../../DesktopEditor/common/File.h"

#include <cmath>
#include <cwchar>
#include <map>

namespace PPT
{
namespace
{
std::vector<XmlUtils::CXmlNode> GetChildren(XmlUtils::CXmlNode& node)
{
    std::vector<XmlUtils::CXmlNode> children;
    node.GetChilds(children);
    return children;
}
bool IsOn(const std::wstring& value)
{
    return L"1" == value || L"true" == value;
}
double GetNumber(XmlUtils::CXmlNode& node, const std::wstring& name)
{
    return std::wcstod(node.GetAttribute(name).c_str(), nullptr);
}
std::wstring GetXml(XmlUtils::CXmlNode& parent, const std::wstring& name)
{
    XmlUtils::CXmlNode node;
    return parent.GetNode(name, node) ? node.GetXml() : L"";
}
// Sets an attribute of the first element with this name
void SetAttribute(std::wstring& xml, const std::wstring& element, const std::wstring& attribute, double value)
{
    const size_t start = xml.find(L"<" + element + L" ");
    const std::wstring name = L" " + attribute + L"=\"";
    const size_t found = std::wstring::npos == start ? start : xml.find(name, start);
    if (std::wstring::npos == found || found > xml.find(L'>', start))
        return;
    const size_t begin = found + name.length();
    xml.replace(begin, xml.find(L'"', begin) - begin, std::to_wstring(std::llround(value)));
}
// Without the element around the position
void RemoveElement(std::wstring& xml, size_t position)
{
    const size_t start = xml.rfind(L'<', position), end = xml.find(L'>', position);
    if (std::wstring::npos == start || std::wstring::npos == end)
        return;
    size_t last = end + 1;
    if (L'/' != xml[end - 1])
    {
        const std::wstring close = L"</" + xml.substr(start + 1, xml.find_first_of(L" >", start) - start - 1) + L">";
        const size_t found = xml.find(close, end);
        if (std::wstring::npos == found)
            return;
        last = found + close.length();
    }
    xml.erase(start, last - start);
}
}

bool CModernPicture::Load(const std::vector<unsigned char>& package)
{
    *this = CModernPicture();
    std::string xml;
    for (const wchar_t* kind : {L"sp", L"pic"})
    {
        const std::wstring name = 0 == std::wcscmp(kind, L"sp") ? L"shapexml.xml" : L"picturexml.xml";
        std::vector<XmlUtils::CXmlNode> relations;
        if (package.empty() || !ModernPackage::GetFile(package, L"drs/" + name, xml))
            continue;
        if (!m_shape.FromXmlStringA(xml) || kind != XmlUtils::GetNameNoNS(m_shape.GetName()) ||
            !ModernPackage::GetRelations(package, L"drs/_rels/" + name + L".rels", relations) || !LoadRelations(package, relations))
            return false;
        m_kind = kind;
        break;
    }

    // Without offsets it isn't a picture of the shape
    m_position.Load(package);
    XmlUtils::CXmlNode properties, transform, offset, extent;
    if (m_kind.empty() || !m_position.HasOffsets() || !m_shape.GetNode(L"p:spPr", properties) ||
        !properties.GetNode(L"a:xfrm", transform) || !transform.GetNode(L"a:off", offset) || !transform.GetNode(L"a:ext", extent))
        return false;

    ModernPackage::CPosition::Rect original;
    original.x = GetNumber(offset, L"x");
    original.y = GetNumber(offset, L"y");
    original.cx = GetNumber(extent, L"cx");
    original.cy = GetNumber(extent, L"cy");
    if (original.cx <= 0 || original.cy <= 0)
        return false;
    m_position.SetOriginal(original);
    m_isTurned = 0 != GetNumber(transform, L"rot");
    m_isMirrored = IsOn(transform.GetAttribute(L"flipH")) || IsOn(transform.GetAttribute(L"flipV"));
    return true;
}
bool CModernPicture::LoadRelations(const std::vector<unsigned char>& package, std::vector<XmlUtils::CXmlNode>& relations)
{
    for (XmlUtils::CXmlNode& node : relations)
    {
        const std::wstring type = node.GetAttribute(L"Type"), folder = L"media/";
        const bool external = L"External" == node.GetAttribute(L"TargetMode");
        Relation relation;
        relation.id = node.GetAttribute(L"Id");
        relation.target = node.GetAttribute(L"Target");
        if (ModernPackage::EndsWith(type, L"/image") && !external && 0 == relation.target.compare(0, folder.length(), folder) &&
            std::wstring::npos == relation.target.find_first_of(L"/\\", folder.length()))
        {
            relation.extension = ModernPackage::GetImageExtension(relation.target);
            if (relation.extension.empty() || !ModernPackage::GetFile(package, L"drs/" + relation.target, relation.image))
                return false;
        }
        else if (!external || !ModernPackage::EndsWith(type, L"/hyperlink"))
        {
            return false;
        }
        m_relations.push_back(relation);
    }
    return true;
}

bool CModernPicture::GetPosition(const ModernPackage::CPosition::Rect& picture, ModernPackage::CPosition::Rect& position) const
{
    // The sides of a turned shape are not those of its picture
    if (m_isTurned && !m_position.IsSameSize(picture))
        return false;
    position = m_position.Get(picture);
    return true;
}

// A placeholder has its look from the layout. Here it is written out, with what isn't visible too
std::wstring CModernPicture::GetPlaceholderProperties(bool hasPosition)
{
    XmlUtils::CXmlNode properties;
    if (!m_shape.GetNode(L"p:spPr", properties))
        return L"<p:spPr/>";

    XmlUtils::CXmlNode scene, camera, form;
    const bool isFlat = (!properties.GetNode(L"a:scene3d", scene) || !scene.GetNode(L"a:camera", camera) || L"orthographicFront" == camera.GetAttribute(L"prst")) &&
        (!properties.GetNode(L"a:sp3d", form) || (GetChildren(form).empty() && 0 == GetNumber(form, L"z") &&
                                                 0 == GetNumber(form, L"extrusionH") && 0 == GetNumber(form, L"contourW")));
    std::wstring result;
    for (XmlUtils::CXmlNode& node : GetChildren(properties))
    {
        const std::wstring name = node.GetName();
        if ((L"a:xfrm" == name && !hasPosition) || (L"a:prstGeom" == name && L"rect" == node.GetAttribute(L"prst")) ||
            (L"a:effectLst" == name && GetChildren(node).empty()) || ((L"a:scene3d" == name || L"a:sp3d" == name) && isFlat))
            continue;
        result += node.GetXml();
    }
    const std::wstring mode = properties.GetAttribute(L"bwMode");
    return L"<p:spPr" + (mode.empty() ? mode : L" bwMode=\"" + mode + L"\"") + L">" + result + L"</p:spPr>";
}

std::wstring CModernPicture::Write(CMediaManager& media, CRelsGenerator& rels, const Properties& properties)
{
    const std::wstring nonVisual = L"sp" == m_kind ? L"p:nvSpPr" : L"p:nvPicPr", locks = L"sp" == m_kind ? L"p:cNvSpPr" : L"p:cNvPicPr";

    std::wstring shape = properties.placeholder.empty() ? GetXml(m_shape, L"p:spPr") : GetPlaceholderProperties(properties.hasPosition);
    SetAttribute(shape, L"a:off", L"x", properties.position.x);
    SetAttribute(shape, L"a:off", L"y", properties.position.y);
    SetAttribute(shape, L"a:ext", L"cx", properties.position.cx);
    SetAttribute(shape, L"a:ext", L"cy", properties.position.cy);
    shape = GetXml(m_shape, L"p:blipFill") + shape + GetXml(m_shape, L"p:style") + GetXml(m_shape, L"p:txBody") + GetXml(m_shape, L"p:extLst");
    WriteRelations(shape, media, rels);
    WriteSlideLinks(shape, media, rels);

    std::wstring result = L"<p:" + m_kind + (IsOn(m_shape.GetAttribute(L"useBgFill")) ? L" useBgFill=\"1\"><" : L"><") + nonVisual +
        L"><p:cNvPr id=\"" + std::to_wstring(properties.id) + L"\"";
    XmlUtils::CXmlNode node, name;
    const bool hasName = m_shape.GetNode(nonVisual, node) && node.GetNode(L"p:cNvPr", name);
    for (const wchar_t* attribute : {L"name", L"descr", L"title"})
    {
        const std::wstring value = hasName ? name.GetAttribute(attribute) : L"";
        if (!value.empty() || 0 == std::wcscmp(attribute, L"name"))
            result += std::wstring(L" ") + attribute + L"=\"" + XmlUtils::EncodeXmlStringExtend(value, true) + L"\"";
    }
    result += (properties.hidden ? L" hidden=\"1\">" : L">") + properties.actions + (hasName ? GetXml(name, L"a:extLst") : L"") + L"</p:cNvPr>";
    const std::wstring lockXml = hasName ? GetXml(node, locks) : L"";
    result += lockXml.empty() ? L"<" + locks + L"/>" : lockXml;
    return result + L"<p:nvPr>" + properties.placeholder + L"</p:nvPr></" + nonVisual + L">" + shape + L"</p:" + m_kind + L">";
}
void CModernPicture::WriteRelations(std::wstring& shape, CMediaManager& media, CRelsGenerator& rels) const
{
    std::map<std::wstring, std::wstring> ids;
    for (const Relation& relation : m_relations)
    {
        if (relation.extension.empty())
        {
            ids[relation.id] = rels.WriteHyperlink(relation.target, true);
            continue;
        }
        const std::wstring image = media.GetTempMedia() + FILE_SEPARATOR_STR + L"modern_" + std::to_wstring(media.GetNextModernPicture()) + relation.extension;
        ModernPackage::WriteFile(image, relation.image);
        ids[relation.id] = rels.WriteImage(image);
    }
    for (const std::wstring& attribute : {std::wstring(L" r:id=\""), std::wstring(L" r:embed=\""), std::wstring(L" r:link=\"")})
    {
        for (size_t start = shape.find(attribute); std::wstring::npos != start; start = shape.find(attribute, start))
        {
            start += attribute.length();
            const size_t length = shape.find(L'"', start) - start;
            const auto found = ids.find(shape.substr(start, length));
            if (ids.end() != found)
                shape.replace(start, length, found->second);
        }
    }
}
// Links to slides have no relation, but the number of the slide: ppaction://hlinksldjump?num=2
void CModernPicture::WriteSlideLinks(std::wstring& shape, const CMediaManager& media, CRelsGenerator& rels)
{
    const std::wstring action = L"ppaction://hlinksldjump", number = L"?num=", id = L" r:id=\"\"";
    for (size_t start = shape.find(action + number); std::wstring::npos != start; start = shape.find(action + number, start))
    {
        const size_t query = start + action.length(), element = shape.rfind(L'<', start);
        const unsigned long slide = std::wcstoul(shape.c_str() + query + number.length(), nullptr, 10);
        if (0 == slide || slide > media.GetSlides())
        {
            RemoveElement(shape, start); // the slide was deleted
            start = element;
            continue;
        }
        shape.erase(query, shape.find(L'"', query) - query);
        const size_t empty = shape.find(id, element);
        if (std::wstring::npos != empty && empty < shape.find(L'>', element))
            shape.replace(empty, id.length(), L" r:id=\"" + rels.WriteHyperlinkMedia(L"slide" + std::to_wstring(slide) + L".xml", false, false,
                L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/slide") + L"\"");
        start = element + 1;
    }
}
}
