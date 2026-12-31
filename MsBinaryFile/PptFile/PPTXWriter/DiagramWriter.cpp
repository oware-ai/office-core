/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "DiagramWriter.h"
#include "ImageManager.h"
#include "../../../DesktopEditor/common/Directory.h"
#include "../../../DesktopEditor/common/File.h"
#include "../../../DesktopEditor/xml/include/xmlutils.h"
#include "../../../OfficeUtils/src/OfficeUtils.h"

#include <cmath>
#include <cstdlib>

namespace PPT
{
namespace
{
const std::wstring g_relations = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
const std::wstring g_drawing = L"http://schemas.microsoft.com/office/2007/relationships/diagramDrawing";
const std::wstring g_folder = L"drs/diagrams/";

struct Kind
{
    const wchar_t* attribute;   // of dgm:relIds
    const wchar_t* relation;
    const wchar_t* name;
    const wchar_t* contentType;
};
const Kind g_kinds[] = {
    {L"r:dm", L"diagramData", L"data", L"application/vnd.openxmlformats-officedocument.drawingml.diagramData+xml"},
    {L"r:lo", L"diagramLayout", L"layout", L"application/vnd.openxmlformats-officedocument.drawingml.diagramLayout+xml"},
    {L"r:qs", L"diagramQuickStyle", L"quickStyle", L"application/vnd.openxmlformats-officedocument.drawingml.diagramStyle+xml"},
    {L"r:cs", L"diagramColors", L"colors", L"application/vnd.openxmlformats-officedocument.drawingml.diagramColors+xml"}};

// "../media/image1.png" of drs/diagrams, "" if it is somewhere else
std::wstring GetMediaName(const std::wstring& target)
{
    for (const std::wstring& folder : {std::wstring(L"../media/"), std::wstring(L"/drs/media/")})
    {
        if (0 == target.compare(0, folder.length(), folder) && std::wstring::npos == target.find_first_of(L"/\\", folder.length()))
            return L"drs/media/" + target.substr(folder.length());
    }
    return L"";
}
// The data names the relation of the drawing
void SetDrawing(std::string& xml, const std::wstring& id)
{
    const std::string attribute = " relId=\"";
    const size_t element = xml.find(":dataModelExt ");
    const size_t start = std::string::npos == element ? element : xml.find(attribute, element);
    if (std::string::npos == start || start > xml.find('>', element))
        return;
    const size_t value = start + attribute.length();
    xml.replace(value, xml.find('"', value) - value, std::string(id.begin(), id.end()));
}
}

bool CDiagramWriter::LoadPart(const std::vector<unsigned char>& package, Part& part, const std::wstring& target) const
{
    const std::wstring folder = L"diagrams/";
    if (0 != target.compare(0, folder.length(), folder) || std::wstring::npos != target.find_first_of(L"/\\", folder.length()))
        return false;

    const std::wstring name = target.substr(folder.length());
    std::vector<XmlUtils::CXmlNode> relations;
    if (!ModernPackage::GetFile(package, g_folder + name, part.xml) || !ModernPackage::GetRelations(package, g_folder + L"_rels/" + name + L".rels", relations))
        return false;

    for (XmlUtils::CXmlNode& node : relations)
    {
        Relation relation;
        relation.id = node.GetAttribute(L"Id");
        relation.type = node.GetAttribute(L"Type");
        relation.target = node.GetAttribute(L"Target");
        relation.external = L"External" == node.GetAttribute(L"TargetMode");
        if (!relation.external && (!ModernPackage::EndsWith(relation.type, L"/image") || ModernPackage::GetImageExtension(relation.target).empty() ||
                                   !ModernPackage::GetFile(package, GetMediaName(relation.target), relation.image)))
            return false;
        part.relations.push_back(relation);
    }
    return true;
}
bool CDiagramWriter::LoadFrame(const std::vector<unsigned char>& package, std::map<std::wstring, std::wstring>& ids)
{
    std::string xml;
    XmlUtils::CXmlNode frame, properties, node, graphic, data, relations;
    if (!ModernPackage::GetFile(package, L"drs/e2oDoc.xml", xml) || !frame.FromXmlStringA(xml) || !frame.GetNode(L"a:graphic", graphic) ||
        !graphic.GetNode(L"a:graphicData", data) || !data.GetNode(L"dgm:relIds", relations))
        return false;
    for (const Kind& kind : g_kinds)
        ids[kind.attribute] = relations.GetAttribute(kind.attribute);

    if (frame.GetNode(L"p:nvGraphicFramePr", properties))
    {
        if (properties.GetNode(L"p:cNvPr", node))
        {
            for (const wchar_t* name : {L"name", L"descr", L"title"})
                m_attributes[name] = node.GetAttribute(name);
        }
        if (properties.GetNode(L"p:cNvGraphicFramePr", node))
            m_locks = node.GetXml();
    }
    if (frame.GetNode(L"p:xfrm", properties))
    {
        Rect position;
        if (properties.GetNode(L"a:off", node))
        {
            position.x = std::wcstod(node.GetAttribute(L"x").c_str(), nullptr);
            position.y = std::wcstod(node.GetAttribute(L"y").c_str(), nullptr);
        }
        if (properties.GetNode(L"a:ext", node))
        {
            position.cx = std::wcstod(node.GetAttribute(L"cx").c_str(), nullptr);
            position.cy = std::wcstod(node.GetAttribute(L"cy").c_str(), nullptr);
        }
        m_position.SetOriginal(position);
    }
    return true;
}
bool CDiagramWriter::Load(const std::vector<unsigned char>& package)
{
    *this = CDiagramWriter();
    if (package.empty())
        return false;

    std::map<std::wstring, std::wstring> ids;
    std::vector<XmlUtils::CXmlNode> relations;
    if (!LoadFrame(package, ids) || !ModernPackage::GetRelations(package, L"drs/_rels/e2oDoc.xml.rels", relations))
        return false;
    m_position.Load(package);

    const auto add = [&](const std::wstring& type, const std::wstring& id, const Kind* kind)
    {
        for (XmlUtils::CXmlNode& node : relations)
        {
            if (node.GetAttribute(L"Type") != type || (kind && node.GetAttribute(L"Id") != id))
                continue;
            Part part;
            part.type = type;
            part.id = kind ? kind->attribute : L"";
            part.name = kind ? kind->name : L"drawing";
            part.contentType = kind ? kind->contentType : L"application/vnd.ms-office.drawingml.diagramDrawing+xml";
            if (!LoadPart(package, part, node.GetAttribute(L"Target")))
                return false;
            m_parts.push_back(part);
            return true;
        }
        return false;
    };
    for (const Kind& kind : g_kinds)
    {
        if (!add(g_relations + kind.relation, ids[kind.attribute], &kind))
            return false;
    }
    add(g_drawing, L"", nullptr); // may be missing, it is drawn again
    return true;
}

std::wstring CDiagramWriter::GetAttribute(const std::wstring& name) const
{
    const auto found = m_attributes.find(name);
    return m_attributes.end() == found ? L"" : found->second;
}

std::wstring CDiagramWriter::Write(CMediaManager& media, CRelsGenerator& rels) const
{
    const std::wstring number = std::to_wstring(media.GetNextDiagram());
    std::map<std::wstring, std::wstring> ids;
    for (const Part& part : m_parts)
        ids[part.id] = rels.WriteHyperlinkMedia(L"../diagrams/" + part.name + number + L".xml", false, true, part.type);

    for (const Part& part : m_parts)
    {
        const std::wstring name = part.name + number + L".xml";
        std::string xml = part.xml;
        if (L"r:dm" == part.id && ids.end() != ids.find(L""))
            SetDrawing(xml, ids[L""]);

        std::wstring relations;
        for (size_t i = 0; i < part.relations.size(); ++i)
        {
            const Relation& relation = part.relations[i];
            std::wstring target = relation.target;
            if (!relation.external)
            {
                const std::wstring image = media.GetTempMedia() + FILE_SEPARATOR_STR + L"diagram_" + part.name + number + L"_" + std::to_wstring(i) + ModernPackage::GetImageExtension(relation.target);
                ModernPackage::WriteFile(image, relation.image);
                target = media.GenerateImage(image);
            }
            relations += L"<Relationship Id=\"" + relation.id + L"\" Type=\"" + relation.type + L"\" Target=\"" + XmlUtils::EncodeXmlString(target) + L"\"" +
                (relation.external ? L" TargetMode=\"External\"/>" : L"/>");
        }
        media.AddDiagramPart(name, part.contentType, xml, relations);
    }

    std::wstring result = L"<a:graphic><a:graphicData uri=\"http://schemas.openxmlformats.org/drawingml/2006/diagram\">"
        L"<dgm:relIds xmlns:dgm=\"http://schemas.openxmlformats.org/drawingml/2006/diagram\"";
    for (const Kind& kind : g_kinds)
        result += std::wstring(L" ") + kind.attribute + L"=\"" + ids[kind.attribute] + L"\"";
    return result + L"/></a:graphicData></a:graphic>";
}
}
