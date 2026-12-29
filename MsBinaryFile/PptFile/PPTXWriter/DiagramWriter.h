/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <map>
#include <string>
#include <vector>

class CMediaManager;
class CRelsGenerator;

namespace PPT
{
// A diagram (SmartArt) is a picture for old programs. The diagram itself is stored in the properties of that picture
class CDiagramWriter
{
public:
    struct Rect
    {
        double x = 0, y = 0, cx = 0, cy = 0; // EMU
    };

    // package: the property metroBlob. False if there is no diagram, or if it uses something that can't be written
    bool Load(const std::vector<unsigned char>& package);

    // The position of the diagram, whose picture is larger when it has effects.
    // Old programs can't change a diagram, but its picture may have been moved or resized with them
    Rect GetPosition(const Rect& picture) const;

    std::wstring GetAttribute(const std::wstring& name) const;  // of p:cNvPr, "" if there is none
    std::wstring GetLocks() const { return m_locks; }           // p:cNvGraphicFramePr

    // Writes the parts of the diagram, returns a:graphic
    std::wstring Write(CMediaManager& media, CRelsGenerator& rels) const;

private:
    struct Relation
    {
        std::wstring id, type, target;
        bool external = false;
        std::string image;                                      // content of the image
    };
    struct Part
    {
        std::wstring id, type;                                  // relation to the slide
        std::wstring name, contentType;
        std::string xml;
        std::vector<Relation> relations;
    };

    bool LoadPart(const std::vector<unsigned char>& package, Part& part, const std::wstring& target) const;
    bool LoadFrame(const std::vector<unsigned char>& package, std::map<std::wstring, std::wstring>& ids);
    void LoadOffsets(const std::vector<unsigned char>& package);

    std::vector<Part> m_parts;
    std::map<std::wstring, std::wstring> m_attributes;
    std::wstring m_locks;
    Rect m_position;
    double m_left = 0, m_top = 0, m_right = 0, m_bottom = 0;    // how much larger the picture is, relative to the diagram
};
}
