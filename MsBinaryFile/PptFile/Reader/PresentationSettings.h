/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace PPT
{
// The settings of the presentation for the views, the slide show and printing
class PresentationSettings
{
public:
    struct NamedShow
    {
        std::wstring name;
        std::vector<unsigned int> slides; // ids of the slides
    };

    int firstSlideNumber = 1;
    std::wstring slideSizeType;             // empty for a custom size
    bool hideTitlePlaceholders = false;     // of the title slide
    bool showComments = true;
    std::vector<NamedShow> namedShows;

    // data: the records in the container of the document
    void Read(const std::vector<unsigned char>& data);

    // gridX, gridY: distance of the grid lines in EMU, 0 if not known
    std::wstring GetViewProperties(long gridX, long gridY) const;
    // <p:prnPr/> and <p:showPr/>, empty if the file doesn't have them
    std::wstring GetShowProperties() const;
    // the guides of the slides for newer versions, empty if there are none
    std::wstring GetGuideExtension() const;

private:
    struct View
    {
        bool exists = false;
        bool snapToGrid = true;
        bool snapToObjects = false;
        bool showGuides = false;
        bool varScale = false;
        long scale[4] = {100, 100, 100, 100};
        long originX = 0, originY = 0;
        std::vector<std::pair<bool, long>> guides; // horizontal, position
    };
    struct Record
    {
        unsigned int type, instance;
        const unsigned char* data;
        size_t size;
    };
    static std::vector<Record> GetRecords(const unsigned char* data, size_t size);
    static void ReadZoom(const Record& record, View& view);
    static void ReadView(const Record& record, View& view);
    static std::wstring GetScale(const View& view);
    static std::wstring GetCommonView(const View& view);

    View m_slides, m_notes, m_notesText;
    long m_left = 0, m_top = 0;             // parts of 100000, negative for autoAdjust
    bool m_hasNormalView = false;

    std::wstring m_print, m_show;
};
}
