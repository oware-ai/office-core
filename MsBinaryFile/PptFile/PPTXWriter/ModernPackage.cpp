/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "ModernPackage.h"

#include "../../../DesktopEditor/common/File.h"
#include "../../../OfficeUtils/src/OfficeUtils.h"

#include <cmath>
#include <cwchar>
#include <utility>

namespace PPT
{
namespace ModernPackage
{
namespace
{
const double g_unit = 1587.5; // EMU in a unit of old presentations

bool IsNear(double first, double second)
{
    return std::abs(first - second) <= 2 * g_unit;
}
}

bool GetFile(const std::vector<unsigned char>& package, const std::wstring& name, std::string& content)
{
    COfficeUtils utils(nullptr);
    BYTE* data = nullptr;
    ULONG size = 0;
    const bool found = S_OK == utils.LoadFileFromArchive(const_cast<BYTE*>(package.data()), package.size(), name, &data, size) && data;
    if (found)
        content.assign((const char*)data, size);
    delete[] data;
    return found;
}
bool GetRelations(const std::vector<unsigned char>& package, const std::wstring& name, std::vector<XmlUtils::CXmlNode>& relations)
{
    std::string xml;
    XmlUtils::CXmlNode root;
    if (!GetFile(package, name, xml))
        return true; // none
    if (!root.FromXmlStringA(xml))
        return false;
    root.GetNodes(L"Relationship", relations);
    return true;
}
bool EndsWith(const std::wstring& text, const std::wstring& end)
{
    return text.length() >= end.length() && 0 == text.compare(text.length() - end.length(), end.length(), end);
}
std::wstring GetImageExtension(const std::wstring& name)
{
    const size_t dot = name.rfind(L'.');
    const std::wstring extension = std::wstring::npos == dot ? L"" : name.substr(dot);
    for (const wchar_t* known : {L".png", L".jpg", L".jpeg", L".gif", L".bmp", L".wmf", L".emf"})
    {
        if (extension == known)
            return extension;
    }
    return L"";
}
bool WriteFile(const std::wstring& path, const std::string& content)
{
    NSFile::CFileBinary file;
    return file.CreateFileW(path) && file.WriteFile((const BYTE*)content.data(), (DWORD)content.size());
}

void CPosition::Load(const std::vector<unsigned char>& package)
{
    std::string xml;
    XmlUtils::CXmlNode root, offsets;
    if (!GetFile(package, L"drs/downrev.xml", xml) || !root.FromXmlStringA(xml) || !root.GetNode(L"a:preciseEffectOffsets", offsets))
        return;

    m_hasOffsets = true;
    const std::pair<const wchar_t*, double*> sides[] = {{L"a:l", &m_left}, {L"a:t", &m_top}, {L"a:r", &m_right}, {L"a:b", &m_bottom}};
    for (const auto& side : sides)
    {
        XmlUtils::CXmlNode node;
        const double size = offsets.GetNode(side.first, node) ? std::wcstod(node.GetAttribute(L"d").c_str(), nullptr) : 0;
        if (size > 0)
            *side.second = std::wcstod(node.GetAttribute(L"n").c_str(), nullptr) / size;
    }
}
CPosition::Rect CPosition::Get(const Rect& picture) const
{
    const double width = 1 + m_right - m_left, height = 1 + m_bottom - m_top;
    if (width <= 0 || height <= 0)
        return picture;

    Rect result;
    result.cx = picture.cx / width;
    result.cy = picture.cy / height;
    result.x = picture.x - m_left * result.cx;
    result.y = picture.y - m_top * result.cy;

    // Not moved: the exact position, as old presentations have larger units
    if (m_original.cx > 0 && IsNear(result.x, m_original.x) && IsNear(result.y, m_original.y) &&
        IsNear(result.cx, m_original.cx) && IsNear(result.cy, m_original.cy))
        return m_original;
    return result;
}
bool CPosition::IsSameSize(const Rect& picture) const
{
    const Rect position = Get(picture);
    return IsNear(position.cx, m_original.cx) && IsNear(position.cy, m_original.cy);
}
}
}
