/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include "ModernPackage.h"

#include <string>
#include <vector>

class CMediaManager;
class CRelsGenerator;

namespace PPT
{
// Text that is struck through, in columns, with an outline..., or a picture with soft edges, a reflection...:
// old programs get a picture of how it looks. The shape itself is stored in the properties of that picture
class CModernPicture
{
public:
    // package: the property metroBlob. False if there is no shape, or if it uses something that can't be written
    bool Load(const std::vector<unsigned char>& package);

    // The position of the shape. False if the picture was changed in a way that the shape can't follow
    bool GetPosition(const ModernPackage::CPosition::Rect& picture, ModernPackage::CPosition::Rect& position) const;

    // Not turned or mirrored
    bool IsUpright() const { return !m_isTurned && !m_isMirrored; }

    struct Properties
    {
        int id = 0;
        bool hidden = false;
        std::wstring actions;               // hyperlinks of the shape
        std::wstring placeholder;           // <p:ph>
        bool hasPosition = true;            // false: a placeholder with the position of its layout
        ModernPackage::CPosition::Rect position;
    };
    // Writes the images of the shape and returns <p:sp> or <p:pic>
    std::wstring Write(CMediaManager& media, CRelsGenerator& rels, const Properties& properties);

private:
    struct Relation
    {
        std::wstring id, target;
        std::string image; // content
        std::wstring extension; // "": a hyperlink
    };

    bool LoadRelations(const std::vector<unsigned char>& package, std::vector<XmlUtils::CXmlNode>& relations);
    std::wstring GetPlaceholderProperties(bool hasPosition);
    void WriteRelations(std::wstring& shape, CMediaManager& media, CRelsGenerator& rels) const;
    static void WriteSlideLinks(std::wstring& shape, const CMediaManager& media, CRelsGenerator& rels);

    std::wstring m_kind; // sp, pic
    XmlUtils::CXmlNode m_shape;
    std::vector<Relation> m_relations;
    ModernPackage::CPosition m_position;
    bool m_isTurned = false, m_isMirrored = false;
};
}
