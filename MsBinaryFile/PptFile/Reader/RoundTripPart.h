/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

namespace PPT
{
class CUnknownRoundTrip;

// A part of the presentation that a newer PowerPoint stored in the old file next to the old records
struct RoundTripPart
{
    std::wstring xml;                           // the part without the XML declaration
    std::map<std::wstring, std::wstring> images; // relation id -> image file

    bool empty() const { return xml.empty(); }
    void clear() { xml.clear(); images.clear(); }

    // false if there is no such part, or if it uses something that is not in the package
    bool Load(const CUnknownRoundTrip* pRecord, const std::wstring& tempPath, const std::vector<std::wstring>& partPath);

    // the XML with new relation ids, writeImage adds an image and returns its id
    std::wstring GetXml(const std::function<std::wstring(const std::wstring&)>& writeImage) const;
};

// A placeholder of a slide layout, slides refer to it by the id of its shape
struct RoundTripPlaceholder
{
    std::wstring ph;            // <p:ph .../>
    std::wstring type;
    bool hasTransform = false;  // it has its own position
    bool hasPosition = false;   // the position below is known and not rotated or flipped
    bool isOnSlide = false;     // a placeholder of a slide, not of the layout
    double x = 0, y = 0, cx = 0, cy = 0; // EMU
};

namespace RoundTrip
{
// The colors of the theme in the order of the old color scheme, -1 for a color that can't be told
std::vector<long> GetThemeColors(const std::wstring& themeXml, const std::wstring& clrMap);
// The font of the headings and of the body
bool GetThemeFonts(const std::wstring& themeXml, std::wstring& major, std::wstring& minor);

struct TextLevel
{
    double size = 0;    // points, 0 if not given
    int bold = -1;      // -1 if not given
    int italic = -1;
    std::wstring font;  // +mj-lt, +mn-lt or a name
    std::wstring align; // empty if not given
    std::wstring color; // scheme color or RRGGBB, empty if not given or changed by a transform
    std::wstring bullet;// the character, empty if there is none or it isn't given
    bool noBullet = false;
};
// style: titleStyle, bodyStyle or otherStyle; the levels that are given, by number from 0
std::map<int, TextLevel> GetTextLevels(const std::wstring& stylesXml, const std::wstring& style);

// the relation of a placeholder to its master: title, body, dt, ftr, sldNum or hdr
std::wstring GetMasterType(const std::wstring& type);

// shape id -> placeholder
std::map<unsigned int, RoundTripPlaceholder> GetPlaceholders(const std::wstring& layoutXml);
// the names of the shapes that are not placeholders
std::vector<std::wstring> GetShapeNames(const std::wstring& layoutXml);
}
}
