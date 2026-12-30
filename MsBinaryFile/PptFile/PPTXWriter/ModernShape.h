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
// The original of a shape that a newer PowerPoint stored next to the old records. The records have the colors as they looked,
// the original has the style of the shape and the colors of the theme. An old program changes only the records,
// so the original counts as long as both look the same.
class CModernShape
{
public:
    struct Color
    {
        double r = 0, g = 0, b = 0, alpha = 1; // 0..1
    };
    struct Rect
    {
        double x = 0, y = 0, cx = 0, cy = 0; // EMU
    };
    enum class Fill
    {
        None, Solid, Gradient
    };
    struct Look
    {
        Fill fill = Fill::None;
        std::vector<Color> fillColors;
        bool line = false, dash = false, headEnd = false, tailEnd = false;
        double lineWidth = 0;
        Color lineColor;
        bool shadow = false, outerShadow = false;
        double shadowDistance = 0;
        Color shadowColor;
    };

    // theme: with the colors and styles, colorMap: <p:clrMap .../> of the master
    bool Load(const std::wstring& shape, const std::wstring& theme, const std::wstring& colorMap);

    // oldProperties: fill, line and effects made of the old records
    bool IsSameLook(const std::wstring& oldProperties);
    // fill, line, effects and what belongs to them
    const std::wstring& GetProperties() const { return m_properties; }
    // -1: none, 0: light and bevels, 1: also a depth
    int Get3D();
    // <p:style>, empty if the shape has none
    const std::wstring& GetStyle() const { return m_style; }
    // The position without the rounding of old presentations. false: moved, or not known
    bool GetPosition(const Rect& oldPosition, Rect& position) const;
    // Colors of the theme in the text in place of the fixed ones
    std::wstring RestoreTextColors(const std::wstring& text);

    // Text that was made smaller to fit in its shape: old presentations only have the small sizes.
    // Gives back the text with its own sizes and the setting, or the same text if it was changed since
    std::wstring RestoreAutofit(const std::wstring& text);

private:
    bool GetColor(XmlUtils::CXmlNode& parent, const Color* placeholder, Color& color);
    bool ReadColor(XmlUtils::CXmlNode& node, const Color* placeholder, Color& color);
    bool GetFill(XmlUtils::CXmlNode& fill, const Color* placeholder, Look& look);
    bool GetLine(XmlUtils::CXmlNode& line, const Color* placeholder, Look& look);
    bool GetShadow(XmlUtils::CXmlNode& effects, const Color* placeholder, Look& look);
    bool GetLook(XmlUtils::CXmlNode& properties, XmlUtils::CXmlNode* style, Look& look);
    bool GetThemeStyle(const std::wstring& list, int index, XmlUtils::CXmlNode& node);

    XmlUtils::CXmlNode m_shape, m_colors, m_styles, m_colorMap;
    std::wstring m_properties, m_style;
    bool m_hasPosition = false;
    Rect m_position;
};
}
