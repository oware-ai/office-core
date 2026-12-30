/*
 * Copyright (C) Ascensio System SIA, 2009-2026
 *
 * This program is a free software product. You can redistribute it and/or
 * modify it under the terms of the GNU Affero General Public License (AGPL)
 * version 3 as published by the Free Software Foundation, together with the
 * additional terms provided in the LICENSE file.
 *
 * This program is distributed WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. For
 * details, see the GNU AGPL at: https://www.gnu.org/licenses/agpl-3.0.html
 *
 * You can contact Ascensio System SIA by email at info@onlyoffice.com
 * or by postal mail at 20A-6 Ernesta Birznieka-Upisha Street, Riga,
 * LV-1050, Latvia, European Union.
 *
 * The interactive user interfaces in modified versions of the Program
 * are required to display Appropriate Legal Notices in accordance with
 * Section 5 of the GNU AGPL version 3.
 *
 * No trademark rights are granted under this License.
 *
 * All non-code elements of the Product, including illustrations,
 * icon sets, and technical writing content, are licensed under the
 * Creative Commons Attribution-ShareAlike 4.0 International License:
 * https://creativecommons.org/licenses/by-sa/4.0/legalcode
 *
 * This license applies only to such non-code elements and does not
 * modify or replace the licensing terms applicable to the Program's
 * source code, which remains licensed under the GNU Affero General
 * Public License v3.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */

/*
 * SPDX-FileCopyrightText: Euro-Office contributors
 * Modified by Euro-Office contributors, see MODIFICATIONS.txt
 */
#pragma once

#include <string>
#ifndef DISABLE_FILE_DOWNLOADER
#include "../../../Common/Network/FileTransporter/include/FileTransporter.h"
#endif
#include <boost/algorithm/string.hpp>
#include "../Drawing/Attributes.h"
#include "../../../DesktopEditor/common/File.h"


class CMediaManager
{
private:
    std::map<std::wstring, std::wstring>	m_mapMedia;

    long									m_lIndexNextAudio;
    long									m_lIndexNextVideo;
    long									m_lIndexNextImage;
    long                                    m_lIndexNextOleObject;

    std::wstring							m_strDstMedia;
    std::wstring							m_strTempMedia;
    std::wstring							m_strDstEmbeddings;

    std::wstring                            m_strDstDiagrams;
    std::wstring                            m_strDiagramTypes;
    int                                     m_nDiagrams = 0;
    int                                     m_nModernPictures = 0;
    size_t                                  m_nSlides = 0;

public:
    CMediaManager();
    ~CMediaManager();
    void Clear();
    std::wstring FindMedia(const std::wstring& strInput);

    void SetDstEmbeddings(const std::wstring& strDst);
    void SetDstMedia(const std::wstring& strDst);
    void SetTempMedia(const std::wstring& strSrc);
    void SetDstDiagrams(const std::wstring& strDst);
    const std::wstring& GetTempMedia() const { return m_strTempMedia; }
    const std::wstring& GetDiagramTypes() const { return m_strDiagramTypes; } // for [Content_Types].xml
    int GetNextDiagram() { return ++m_nDiagrams; }
    int GetNextModernPicture() { return ++m_nModernPictures; }
    void SetSlides(size_t nSlides) { m_nSlides = nSlides; }
    size_t GetSlides() const { return m_nSlides; }
    // strRelations: the content of the relations of the part
    void AddDiagramPart(const std::wstring& strName, const std::wstring& strContentType, const std::string& sXml, const std::wstring& strRelations);

    std::wstring GenerateVideo(const std::wstring& strInput, const std::wstring& strExt = L"");
    std::wstring GenerateAudio(const std::wstring& strInput, const std::wstring& strExt = L"");
    std::wstring GenerateOleObject(const std::wstring& strInput);
    std::wstring GenerateImage(const std::wstring& strInput);
    std::wstring GenerateImageJPEG(const std::wstring& strInput);

    std::wstring GenerateMedia(const std::wstring& strInput, const std::wstring& Template, long& Indexer, const std::wstring& strDefaultExt);
    std::wstring GenerateEmbedding(const std::wstring& strInput, const std::wstring& Template, long& Indexer, const std::wstring& strDefaultExt);

    void WriteAudioCollection(const std::vector<PPT::CExFilesInfo>& audioCont);
    bool IsNeedDownload(const std::wstring& strFile);
};

std::wstring CorrectXmlString3(const std::wstring & str);
class CRelsGenerator
{
private:
    PPT::CStringWriter               m_oWriter;
    int										m_lNextRelsID;
    std::map<std::wstring, int>				m_mapMediaRelsID;
    CMediaManager* m_pManager;
    std::map<std::wstring, std::wstring>	m_mapHyperlinks;

public:
    CRelsGenerator(CMediaManager* pManager);
    ~CRelsGenerator();
    void Clear();

    void StartMaster(int nIndexTheme, int nStartLayoutIndex, int nCountLayouts);

    std::wstring WriteFile(const std::wstring& strPath);

    void StartNotes(int nIndexSlide, bool bMaster);
    void StartSlide(int nIndexLayout, int nIndexNotes);
    void CloseRels();
    void SaveRels(const std::wstring& strFile);
    std::wstring WriteHyperlink(const std::wstring& strHyperlink, bool isExternal = false);
    void StartLayout(int nIndexTheme);
    void StartTheme();

    std::wstring WriteHyperlinkMedia(const std::wstring& strMedia, bool bExternal = true, bool newRIdAlways = false, std::wstring strRelsType = L"http://schemas.microsoft.com/office/2007/relationships/media");
    std::wstring WriteHyperlinkImage(const std::wstring& strImage, bool bExternal = true);
    std::wstring WriteHyperlinkAudio(const std::wstring& strImage, bool bExternal = true);
    std::wstring WriteHyperlinkVideo(const std::wstring& strImage, bool bExternal = true);
    std::wstring WriteHyperlinkOleObject(const std::wstring& strImage, bool bExternal = true);
    std::wstring WriteMedia(const std::wstring& strMediaPath);
    std::wstring WriteImage(const std::wstring& strImagePath);
    void WriteComments(int nIndexSlide);
    std::wstring WriteSlideRef(const std::wstring& strLocation);
    std::wstring WriteAudio(const std::wstring& strAudioPath, bool& bExternal);
    std::wstring WriteVideo(const std::wstring& strVideoPath, bool& bExternal);
    std::wstring WriteOleObject(const std::wstring& strOleObjectPath);

    int getRId()const { return m_lNextRelsID; }
    CMediaManager* GetManager() const { return m_pManager; }
};
