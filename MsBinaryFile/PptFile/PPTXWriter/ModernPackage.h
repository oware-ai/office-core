/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include "../../../DesktopEditor/xml/include/xmlutils.h"

#include <string>
#include <vector>

namespace PPT
{
// What old programs can't show is a picture for them. The original is a package in the properties of that picture
// (metroBlob): drs/..., with its images in drs/media
namespace ModernPackage
{
bool GetFile(const std::vector<unsigned char>& package, const std::wstring& name, std::string& content);
// True without relations if there is no such file
bool GetRelations(const std::vector<unsigned char>& package, const std::wstring& name, std::vector<XmlUtils::CXmlNode>& relations);
bool EndsWith(const std::wstring& text, const std::wstring& end);
// The extension if the package of the presentation has a type for it
std::wstring GetImageExtension(const std::wstring& name);
bool WriteFile(const std::wstring& path, const std::string& content);

// Where the original is. Its picture is larger when it has effects, or text that is turned
class CPosition
{
public:
    struct Rect
    {
        double x = 0, y = 0, cx = 0, cy = 0; // EMU
    };

    void Load(const std::vector<unsigned char>& package);
    bool HasOffsets() const { return m_hasOffsets; }
    void SetOriginal(const Rect& original) { m_original = original; }
    const Rect& GetOriginal() const { return m_original; }

    // Old programs can't change the original, but the picture may have been moved or resized with them
    Rect Get(const Rect& picture) const;
    bool IsSameSize(const Rect& picture) const;

private:
    Rect m_original;
    bool m_hasOffsets = false;
    double m_left = 0, m_top = 0, m_right = 0, m_bottom = 0; // how much larger the picture is, relative to the original
};
}
}
