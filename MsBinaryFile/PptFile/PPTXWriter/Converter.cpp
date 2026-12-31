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

#include "../Drawing/Document.h"

#include "../../../OOXML/Binary/Presentation/DefaultNotesMaster.h"
#include "../../../OOXML/Binary/Presentation/DefaultNotesTheme.h"

#include "../../../OOXML/PPTXFormat/NotesMaster.h"
#include "../../../OOXML/PPTXFormat/SlideMaster.h"
#include "../../../OOXML/PPTXFormat/HandoutMaster.h"

#include "TableWriter.h"
#include "../Reader/PPTDocumentInfo.h"
#include "../Records/DocInfoListContainer.h"
#include "../Records/Comment10Container.h"

#include "ShapeWriter.h"
#include "StylesWriter.h"

#include "Converter.h"
#include "../Converter/timing.h"
#include "../Converter/Animation/AnimationParser.h"
#include "../Converter/transition.h"

#include "../../Common/Utils/simple_xml_writer.h"

#include "../../../DesktopEditor/common/Directory.h"
#include "../../../DesktopEditor/common/SystemUtils.h"

#include <algorithm>
#include <cwchar>
#include "TitleCase.h"
#include <map>
#include <set>


namespace PPT
{
    namespace NSPPTXWriterConst
    {
        static std::wstring g_string_rels_presentation = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\
                                                    <Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">\
        <Relationship Id=\"rId3\" Type=\"http://schemas.openxmlformats.org/package/2006/relationships/metadata/core-properties\" Target=\"docProps/core.xml\"/>\
        <Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"ppt/presentation.xml\"/>\
        <Relationship Id=\"rId2\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/extended-properties\" Target=\"docProps/app.xml\"/>\
        </Relationships>";

        static std::wstring g_string_core = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\
                                               <cp:coreProperties xmlns:cp=\"http://schemas.openxmlformats.org/package/2006/metadata/core-properties\" xmlns:dc=\"http://purl.org/dc/elements/1.1/\" xmlns:dcterms=\"http://purl.org/dc/terms/\" xmlns:dcmitype=\"http://purl.org/dc/dcmitype/\" xmlns:xsi=\"http://www.w3.org/2001/XMLSchema-instance\">\
        <dc:title>Slide 1</dc:title>\
        <cp:revision>1</cp:revision>\
        </cp:coreProperties>";
    }


    CPPTXWriter::CPPTXWriter(const std::wstring& destPath) : m_strDestPath(destPath)
    {
        m_pDocument = nullptr;
        m_pUserInfo = nullptr;

        m_pShapeWriter = new CShapeWriter();
    }

    CPPTXWriter::~CPPTXWriter()
    {
        RELEASEOBJECT(m_pShapeWriter);
    }

    void CPPTXWriter::CreateFile(CPPTUserInfo* pUserInfo)
    {
        m_pUserInfo = pUserInfo;

        m_pDocument = dynamic_cast<CDocument*>(pUserInfo);

        m_oManager.Clear();
        m_oManager.SetDstMedia(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"media" + FILE_SEPARATOR_STR);
        m_oManager.SetDstEmbeddings(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"embeddings" + FILE_SEPARATOR_STR);
        m_oManager.SetDstDiagrams(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"diagrams" + FILE_SEPARATOR_STR);
       
        m_oManager.SetTempMedia(m_pUserInfo->m_pDocumentInfo->m_pCommonInfo->tempPath);
        
        m_pShapeWriter->InitNextId();

        NSDirectory::CreateDirectory(m_strDestPath);
        NSFile::CFileBinary oFile;
        std::wstring strMemory;

        // _rels
        NSDirectory::CreateDirectory(m_strDestPath + FILE_SEPARATOR_STR + L"_rels");

        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"_rels" + FILE_SEPARATOR_STR + L".rels");
        strMemory = NSPPTXWriterConst::g_string_rels_presentation;
        if (!m_xmlCustom.empty())
            strMemory.insert(strMemory.rfind(L"</Relationships>"), L"<Relationship Id=\"rId4\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/custom-properties\" Target=\"docProps/custom.xml\"/>");
        oFile.WriteStringUTF8(strMemory);
        oFile.CloseFile();

        // docProps
        NSDirectory::CreateDirectory(m_strDestPath + FILE_SEPARATOR_STR + L"docProps");

        // core
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"docProps" + FILE_SEPARATOR_STR + L"core.xml");
        if (m_xmlCore.empty())
            m_xmlCore = NSPPTXWriterConst::g_string_core;
        oFile.WriteStringUTF8(m_xmlCore);
        oFile.CloseFile();

        // app
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"docProps" + FILE_SEPARATOR_STR + L"app.xml");
        WriteApp(oFile);
        oFile.CloseFile();

        // custom
        if (!m_xmlCustom.empty())
        {
            oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"docProps" + FILE_SEPARATOR_STR + L"custom.xml");
            oFile.WriteStringUTF8(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>" + m_xmlCustom);
            oFile.CloseFile();
        }

        LoadComments();
        RestoreTitles();

        // content types
        WriteContentTypes();

        // ppt
        NSDirectory::CreateDirectory(m_strDestPath + FILE_SEPARATOR_STR + L"ppt");
        WritePresInfo();

        m_oManager.SetSlides(m_pDocument->m_arSlides.size());
        WriteAll();
        WriteDiagramTypes();
    }

    void CPPTXWriter::CreateFile(CDocument* pDocument)
    {
        m_pDocument = pDocument;
        m_oManager.Clear();
        m_oManager.SetDstMedia(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"media" + FILE_SEPARATOR_STR);
        m_oManager.SetDstEmbeddings(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"embeddings" + FILE_SEPARATOR_STR);
        m_oManager.SetDstDiagrams(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"diagrams" + FILE_SEPARATOR_STR);

        m_pShapeWriter->InitNextId();

        NSDirectory::CreateDirectory(m_strDestPath);
        NSFile::CFileBinary oFile;
        std::wstring strMemory;

        // _rels
        NSDirectory::CreateDirectory(m_strDestPath + FILE_SEPARATOR_STR + L"_rels");

        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"_rels" + FILE_SEPARATOR_STR + L".rels");
        strMemory = NSPPTXWriterConst::g_string_rels_presentation;
        oFile.WriteStringUTF8(strMemory);
        oFile.CloseFile();

        // docProps
        NSDirectory::CreateDirectory(m_strDestPath + FILE_SEPARATOR_STR + L"docProps");

        // core
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"docProps" + FILE_SEPARATOR_STR + L"core.xml");
        strMemory = NSPPTXWriterConst::g_string_core;
        oFile.WriteStringUTF8(strMemory);
        oFile.CloseFile();

        // app
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"docProps" + FILE_SEPARATOR_STR + L"app.xml");
        WriteApp(oFile);
        oFile.CloseFile();

        // content types
        WriteContentTypes();

        // ppt
        NSDirectory::CreateDirectory(m_strDestPath + FILE_SEPARATOR_STR + L"ppt");
        WritePresInfo();

        m_oManager.SetSlides(m_pDocument->m_arSlides.size());
        WriteAll();
        WriteDiagramTypes();
    }

    void CPPTXWriter::CloseFile()
    {
        m_oManager.Clear();
    }


    // Diagrams are only known when the slides have been written
    void CPPTXWriter::WriteDiagramTypes()
    {
        if (m_oManager.GetDiagramTypes().empty())
            return;

        const std::wstring strFile = m_strDestPath + FILE_SEPARATOR_STR + L"[Content_Types].xml";
        std::wstring strTypes;
        if (!NSFile::CFileBinary::ReadAllTextUtf8(strFile, strTypes))
            return;
        const size_t nEnd = strTypes.rfind(L"</Types>");
        if (std::wstring::npos == nEnd)
            return;

        NSFile::CFileBinary oFile;
        if (oFile.CreateFileW(strFile))
        {
            oFile.WriteStringUTF8(strTypes.insert(nEnd, m_oManager.GetDiagramTypes()));
            oFile.CloseFile();
        }
    }

    void CPPTXWriter::WriteContentTypes()
    {
        std::wstring strContentTypes = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\" ?>\
            <Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">\
            <Default Extension=\"bmp\" ContentType=\"image/bmp\"/>\
            <Default Extension=\"png\" ContentType=\"image/png\"/>\
            <Default Extension=\"jpeg\" ContentType=\"image/jpeg\"/>\
            <Default Extension=\"wmf\" ContentType=\"image/x-wmf\"/>\
            <Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>\
            <Default Extension=\"xml\" ContentType=\"application/xml\"/>\
            <Default Extension=\"gif\" ContentType=\"image/gif\"/>\
            <Default Extension=\"emf\" ContentType=\"image/x-emf\"/>\
            <Default Extension=\"pct\" ContentType=\"image/unknown\"/>\
            <Default Extension=\"wav\" ContentType=\"audio/wav\"/>\
            <Default Extension=\"wma\" ContentType=\"audio/x-ms-wma\"/>\
            <Default Extension=\"mp3\" ContentType=\"audio/unknown\"/>\
            <Default Extension=\"m4a\" ContentType=\"audio/unknown\"/>\
            <Default Extension=\"wmv\" ContentType=\"video/x-ms-wmv\"/>\
            <Default Extension=\"avi\" ContentType=\"video/avi\"/>\
            <Default Extension=\"m4v\" ContentType=\"video/unknown\"/>\
            <Default Extension=\"mp4\" ContentType=\"video/unknown\"/>\
            <Default Extension=\"mov\" ContentType=\"video/unknown\"/>\
            <Default Extension=\"xls\" ContentType=\"application/vnd.ms-excel\"/>\
            <Default Extension=\"xlsx\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet\"/>\
            <Default Extension=\"bin\" ContentType=\"application/vnd.openxmlformats-officedocument.oleObject\" />\
            <Default Extension=\"jpg\" ContentType=\"image/jpeg\"/>";

        if (m_pDocument->m_bMacroEnabled)
        {
            strContentTypes += L"<Override PartName=\"/ppt/presentation.xml\" ContentType=\"application/vnd.ms-powerpoint.presentation.macroEnabled.main+xml\" />\
                <Override PartName=\"/ppt/vbaProject.bin\" ContentType=\"application/vnd.ms-office.vbaProject\" />";
        }
        else
        {
            strContentTypes += L"<Override PartName=\"/ppt/presentation.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.presentation.main+xml\" />";
        }
        strContentTypes += L"<Override PartName=\"/ppt/presProps.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.presProps+xml\" />\
            <Override PartName=\"/ppt/viewProps.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.viewProps+xml\" />\
            <Override PartName=\"/ppt/tableStyles.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.tableStyles+xml\"/>\
            <Override PartName=\"/docProps/core.xml\" ContentType=\"application/vnd.openxmlformats-package.core-properties+xml\" />\
            <Override PartName=\"/docProps/app.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.extended-properties+xml\" />";
        if (!m_xmlCustom.empty())
            strContentTypes += L"<Override PartName=\"/docProps/custom.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.custom-properties+xml\" />";

        int nIndexLayout = 1, nIndexTheme = 1;

        for (size_t nT = 0; nT < m_pDocument->m_arThemes.size(); nT++, nIndexTheme++)
        {
            strContentTypes += L"<Override PartName=\"/ppt/theme/theme" + std::to_wstring(nIndexTheme) + \
                L".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.theme+xml\" />";

            strContentTypes += L"<Override PartName=\"/ppt/slideMasters/slideMaster" + std::to_wstring(nIndexTheme) + \
                L".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.slideMaster+xml\"/>";


            for (size_t nL = 0; nL < m_pDocument->m_arThemes[nT]->m_arLayouts.size(); nL++, nIndexLayout++)
            {
                strContentTypes += L"<Override PartName=\"/ppt/slideLayouts/slideLayout" + std::to_wstring(nIndexLayout) +
                    L".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.slideLayout+xml\"/>";
            }
        }

        if (m_pDocument->m_pNotesMaster)
        {
            strContentTypes += L"<Override PartName=\"/ppt/theme/theme" + std::to_wstring(nIndexTheme++) + L".xml\" \
                ContentType=\"application/vnd.openxmlformats-officedocument.theme+xml\"/>";
            strContentTypes += L"<Override PartName=\"/ppt/notesMasters/notesMaster1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.notesMaster+xml\"/>";
        }
        if (m_pDocument->m_pHandoutMaster)
        {
            strContentTypes += L"<Override PartName=\"/ppt/theme/theme" + std::to_wstring(nIndexTheme++) + L".xml\" \
                ContentType=\"application/vnd.openxmlformats-officedocument.theme+xml\"/>";
            strContentTypes += L"<Override PartName=\"/ppt/handoutMasters/handoutMaster1.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.handoutMaster+xml\"/>";
        }

        for (size_t nS = 0; nS < m_pDocument->m_arSlides.size(); ++nS)
        {
            strContentTypes += L"<Override PartName=\"/ppt/slides/slide" + std::to_wstring(nS + 1)
                + L".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.slide+xml\"/>";
        }

        for (size_t nS = 0; nS < m_pDocument->m_arNotes.size(); ++nS)
        {
            strContentTypes += L"<Override PartName=\"/ppt/notesSlides/notesSlide" + std::to_wstring(nS + 1)
                + L".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.notesSlide+xml\"/>";
        }

        if (!m_arCommentAuthors.empty())
            strContentTypes += L"<Override PartName=\"/ppt/commentAuthors.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.commentAuthors+xml\"/>";
        for (const auto& comments : m_mapComments)
        {
            strContentTypes += L"<Override PartName=\"/ppt/comments/comment" + std::to_wstring(comments.first + 1)
                + L".xml\" ContentType=\"application/vnd.openxmlformats-officedocument.presentationml.comments+xml\"/>";
        }
        strContentTypes += L"</Types>";

        NSFile::CFileBinary oFile;
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"[Content_Types].xml");
        oFile.WriteStringUTF8(strContentTypes);
        oFile.CloseFile();
    }


    void CPPTXWriter::WriteApp(NSFile::CFileBinary& oFile)
    {
        if (m_xmlApp.empty())
        {
            std::wstringstream strm;

            CP_XML_WRITER(strm)
            {
                CP_XML_NODE(L"Properties")
                {
                    CP_XML_ATTR(L"xmlns", L"http://schemas.openxmlformats.org/officeDocument/2006/extended-properties");
                    CP_XML_ATTR(L"xmlns:vt", L"http://schemas.openxmlformats.org/officeDocument/2006/docPropsVTypes");

                    CP_XML_NODE(L"TotalTime")
                    {
                        CP_XML_STREAM() << 0;
                    }
                    CP_XML_NODE(L"Words")
                    {
                        CP_XML_STREAM() << 0;
                    }
                    std::wstring sApplication = NSSystemUtils::GetEnvVariable(NSSystemUtils::gc_EnvApplicationName);
                    if (sApplication.empty())
                        sApplication = NSSystemUtils::gc_EnvApplicationNameDefault;
#if defined(INTVER)
                    std::string s = VALUE2STR(INTVER);
                    sApplication += L"/" + std::wstring(s.begin(), s.end());
#endif
                    CP_XML_NODE(L"Application")
                    {
                        CP_XML_STREAM() << sApplication;
                    }
                    //CP_XML_NODE(L"AppVersion")
                    //{
                    //	CP_XML_STREAM() << L"1.0";
                    //}
                    CP_XML_NODE(L"Paragraphs")
                    {
                        CP_XML_STREAM() << 0;
                    }
                    CP_XML_NODE(L"PresentationFormat")
                    {
                        CP_XML_STREAM() << L"On-screen Show (4:3)";
                    }
                    CP_XML_NODE(L"Slides")
                    {
                        CP_XML_STREAM() << m_pDocument->m_arSlides.size();
                    }
                    CP_XML_NODE(L"Notes")
                    {
                        CP_XML_STREAM() << m_pDocument->m_arNotes.size();
                    }
                    CP_XML_NODE(L"HiddenSlides")
                    {
                        CP_XML_STREAM() << 0;
                    }
                    CP_XML_NODE(L"MMClips")
                    {
                        CP_XML_STREAM() << 0;
                    }
                    CP_XML_NODE(L"ScaleCrop")
                    {
                        CP_XML_STREAM() << L"false";
                    }
                    CP_XML_NODE(L"HeadingPairs")
                    {
                        CP_XML_NODE(L"vt:vector")
                        {
                            CP_XML_ATTR(L"size", 4);
                            CP_XML_ATTR(L"baseType", L"variant");

                            CP_XML_NODE(L"vt:variant")
                            {
                                CP_XML_NODE(L"vt:lpstr")
                                {
                                    CP_XML_STREAM() << L"Theme";
                                }
                            }
                            CP_XML_NODE(L"vt:variant")
                            {
                                CP_XML_NODE(L"vt:i4")
                                {
                                    CP_XML_STREAM() << m_pDocument->m_arThemes.size();
                                }
                            }
                            CP_XML_NODE(L"vt:variant")
                            {
                                CP_XML_NODE(L"vt:lpstr")
                                {
                                    CP_XML_STREAM() << L"Slide Titles";
                                }
                            }
                            CP_XML_NODE(L"vt:variant")
                            {
                                CP_XML_NODE(L"vt:i4")
                                    CP_XML_STREAM() << m_pDocument->m_arSlides.size();
                            }
                        }
                    }
                    CP_XML_NODE(L"TitlesOfParts")
                    {
                        CP_XML_NODE(L"vt:vector")
                        {
                            CP_XML_ATTR(L"size", m_pDocument->m_arSlides.size() + m_pDocument->m_arThemes.size());
                            CP_XML_ATTR(L"baseType", L"lpstr");

                            for (size_t i = 1; i <= m_pDocument->m_arThemes.size(); ++i)
                            {
                                CP_XML_NODE(L"vt:lpstr")
                                {
                                    CP_XML_STREAM() << L"Theme " << i;
                                }
                            }
                            for (size_t i = 1; i <= m_pDocument->m_arSlides.size(); ++i)
                            {
                                CP_XML_NODE(L"vt:lpstr")
                                {
                                    CP_XML_STREAM() << L"Slide " << i;
                                }
                            }
                        }
                    }

                    //CP_XML_NODE(L"Company");
                    CP_XML_NODE(L"LinksUpToDate")
                    {
                        CP_XML_STREAM() << L"false";
                    }
                    CP_XML_NODE(L"SharedDoc")
                    {
                        CP_XML_STREAM() << L"false";
                    }
                    CP_XML_NODE(L"HyperlinksChanged")
                    {
                        CP_XML_STREAM() << L"false";
                    }
                }
            }

            m_xmlApp = strm.str();
        }
        oFile.WriteStringUTF8(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>");
        oFile.WriteStringUTF8(m_xmlApp);
    }

    template<typename T>
    T* CPPTXWriter::GetDocumentTags(const std::wstring& sVersion) const
    {
        if (!m_pUserInfo) return nullptr;

        std::vector<CRecordDocInfoListContainer*> arDocInfo;
        m_pUserInfo->m_oDocument.GetRecordsByType(&arDocInfo, false, true);
        for (CRecordDocInfoListContainer* pDocInfo : arDocInfo)
        {
            if (auto* pTags = dynamic_cast<T*>(pDocInfo->getDocBinaryTagExtension(sVersion)))
                return pTags;
        }
        return nullptr;
    }

    std::wstring CPPTXWriter::GetTableStyles() const
    {
        if (m_pUserInfo)
        {
            std::vector<RoundTripCustomTableStyles12Atom*> arStyles;
            m_pUserInfo->m_oDocument.GetRecordsByType(&arStyles, false, true);

            RoundTripPart styles;
            if (!arStyles.empty() && (styles.Load(arStyles[0], m_pUserInfo->m_pDocumentInfo->m_pCommonInfo->tempPath, {L"ppt", L"tableStyles.xml"}) ||
                                      styles.Load(arStyles[0], m_pUserInfo->m_pDocumentInfo->m_pCommonInfo->tempPath, {L"tableStyles.xml"})) &&
                styles.images.empty())
                return styles.xml;
        }
        return L"<a:tblStyleLst xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" def=\"{5C22544A-7EE6-4342-B048-85BDC9FD1C3A}\"/>";
    }

    void CPPTXWriter::WritePresInfo()
    {
        NSFile::CFileBinary oFile;

        // tableStyles.xml
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"tableStyles.xml");

        oFile.WriteStringUTF8(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>" + GetTableStyles());
        oFile.CloseFile();

        // presProps.xml
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"presProps.xml");
        oFile.WriteStringUTF8(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\" ?>\
                          <p:presentationPr xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\">" +
            (m_pUserInfo ? m_pUserInfo->m_oSettings.GetShowProperties() : L"") +
            L"<p:extLst><p:ext uri=\"{E76CE94A-603C-4142-B9EB-6D1370010A27}\">\
            <p14:discardImageEditData xmlns:p14=\"http://schemas.microsoft.com/office/powerpoint/2010/main\" val=\"0\" /></p:ext>\
            <p:ext uri=\"{D31A062A-798A-4329-ABDD-BBA856620510}\">\
            <p14:defaultImageDpi xmlns:p14=\"http://schemas.microsoft.com/office/powerpoint/2010/main\" val=\"220\" />\
            </p:ext></p:extLst></p:presentationPr>");
        oFile.CloseFile();

        // viewProps.xml
        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"viewProps.xml");
        long nGridX = 0, nGridY = 0;
        if (const CRecordPP10DocBinaryTagExtension* pTags = GetDocumentTags<CRecordPP10DocBinaryTagExtension>(___PPT10))
        {
            nGridX = (long)(pTags->m_nGridSpacingX * 914400. / (576 * 1024));
            nGridY = (long)(pTags->m_nGridSpacingY * 914400. / (576 * 1024));
        }
        const PresentationSettings oSettings = m_pUserInfo ? m_pUserInfo->m_oSettings : PresentationSettings();
        oFile.WriteStringUTF8(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>" + oSettings.GetViewProperties(nGridX, nGridY));
        oFile.CloseFile();

        // presentation.xml + _rels/presentation.xml.rels
        std::wstring strPresRels;

        std::wstring strPresMasters;
        std::wstring strPresSlides;
        std::wstring strNotesIDs;
        std::wstring strHandoutIDs;

        size_t nCountLayouts = 0;

        for (size_t nIndexTheme = 0; nIndexTheme < m_pDocument->m_arThemes.size(); ++nIndexTheme)
        {
            strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(2 * nIndexTheme + 1) +
                L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/slideMaster\" Target=\"slideMasters/slideMaster" +
                std::to_wstring(nIndexTheme + 1) + L".xml\"/>";

            strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(2 * nIndexTheme + 2) +
                L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/theme\" Target=\"theme/theme" +
                std::to_wstring(nIndexTheme + 1) + L".xml\"/>";

            strPresMasters += L"<p:sldMasterId id=\"" + std::to_wstring(0x80000000 + nCountLayouts) + L"\" r:id=\"rId" + std::to_wstring(2 * nIndexTheme + 1) + L"\"/>";

            nCountLayouts += m_pDocument->m_arThemes[nIndexTheme]->m_arLayouts.size();
            nCountLayouts += 1;
        }

        int nCurrentRels = (int)(2 * m_pDocument->m_arThemes.size() + 1);

        if (m_pDocument->m_pNotesMaster)
        {
            strNotesIDs = L"<p:notesMasterIdLst><p:notesMasterId r:id=\"rId" + std::to_wstring(nCurrentRels) + L"\"/></p:notesMasterIdLst>";
            strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels) + L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/notesMaster\" Target=\"notesMasters/notesMaster1.xml\"/>";
            ++nCurrentRels;
        }
        if (m_pDocument->m_pHandoutMaster)
        {
            strHandoutIDs = L"<p:handoutMasterIdLst><p:handoutMasterId r:id=\"rId" + std::to_wstring(nCurrentRels) + L"\"/></p:handoutMasterIdLst>";
            strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels) + L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/handoutMaster\" Target=\"handoutMasters/handoutMaster1.xml\"/>";
            ++nCurrentRels;
        }
        std::map<unsigned int, int> mapSlideRels; // id of the slide in the old file -> relation
        for (size_t nIndexSlide = 0; nIndexSlide < m_pDocument->m_arSlides.size(); ++nIndexSlide, ++nCurrentRels)
        {
            strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels) +
                L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/slide\" Target=\"slides/slide" +
                std::to_wstring(nIndexSlide + 1) + L".xml\" />";

            if (m_pUserInfo && nIndexSlide < m_pUserInfo->m_arrSlidesOrder.size())
                mapSlideRels[m_pUserInfo->m_arrSlidesOrder[nIndexSlide]] = nCurrentRels;

            strPresSlides += L"<p:sldId id=\"" + std::to_wstring(256 + nIndexSlide) + L"\" r:id=\"rId" + std::to_wstring(nCurrentRels) + L"\"/>";
        }

        strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels++) + L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/presProps\" Target=\"presProps.xml\"/>";
        strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels++) + L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/tableStyles\" Target=\"tableStyles.xml\"/>";
        strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels++) + L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/viewProps\" Target=\"viewProps.xml\"/>";

        if (!m_arCommentAuthors.empty())
            strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels++) + L"\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/commentAuthors\" Target=\"commentAuthors.xml\"/>";

        if (m_pDocument->m_bMacroEnabled)
        {
            std::wstring strVbaProject = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"vbaProject.bin";

            if (CDirectory::CopyFile(m_pDocument->m_sVbaProjectFile, strVbaProject))
            {
                strPresRels += L"<Relationship Id=\"rId" + std::to_wstring(nCurrentRels++) + L"\" Type=\"http://schemas.microsoft.com/office/2006/relationships/vbaProject\" Target=\"vbaProject.bin\"/>";
            }
        }
        strPresRels = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\" ?><Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
            + strPresRels + L"</Relationships>";

        std::wstring strPptRels = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"_rels";

        NSDirectory::CreateDirectory(strPptRels);
        oFile.CreateFileW(strPptRels + FILE_SEPARATOR_STR + L"presentation.xml.rels");
        oFile.WriteStringUTF8(strPresRels);
        oFile.CloseFile();

        std::wstring strSizePres = L"<p:sldSz cx=\"" + std::to_wstring(m_pDocument->m_lSlideWidth) +
            L"\" cy=\"" + std::to_wstring(m_pDocument->m_lSlideHeight) +
            L"\"" + (oSettings.slideSizeType.empty() ? L"" : L" type=\"" + oSettings.slideSizeType + L"\"") + L"/><p:notesSz cx=\"" + std::to_wstring(m_pDocument->m_lNotesWidth) +
            L"\" cy=\"" + std::to_wstring(m_pDocument->m_lNotesHeight) + L"\"/>";

        std::wstring strDefaultTextStyle = L"<p:defaultTextStyle>";

        if (!m_pDocument->m_arThemes.empty())
        {
            CStylesWriter styleWriter(m_pDocument->m_arThemes[0].get());
            const nullable<WORD>& oLanguage = m_pUserInfo->m_wLanguage;
            strDefaultTextStyle += CStylesWriter::CompleteDefaultStyles(styleWriter.ConvertStyles(m_pDocument->m_arThemes[0]->m_pStyles[0], 9),
                oLanguage.is_init() ? MS_LCID_converter().get_wstring(oLanguage.get()) : L"");
        }
        strDefaultTextStyle += L"</p:defaultTextStyle>";

        std::wstring strPres = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\" ?>";
        strPres += L"<p:presentation xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\" saveSubsetFonts=\"1\"";
        if ((m_pUserInfo) && (m_pUserInfo->m_bRtl))
        {
            strPres += L" rtl=\"1\"";
        }
        if (oSettings.firstSlideNumber != 1)
            strPres += L" firstSlideNum=\"" + std::to_wstring(oSettings.firstSlideNumber) + L"\"";
        if (oSettings.hideTitlePlaceholders)
            strPres += L" showSpecialPlsOnTitleSld=\"0\"";
        const auto* pTags12 = GetDocumentTags<CRecordPP12DocBinaryTagExtension>(L"___PPT12");
        if (pTags12 && !pTags12->m_bCompressPictures)
            strPres += L" autoCompressPictures=\"0\"";
        strPres += L">";
        strPres += L"<p:sldMasterIdLst>" + strPresMasters + L"</p:sldMasterIdLst>";
        strPres += strNotesIDs;
        strPres += strHandoutIDs;
        strPres += L"<p:sldIdLst>" + strPresSlides + L"</p:sldIdLst>";
        strPres += strSizePres;
        if (!oSettings.namedShows.empty())
        {
            CStringWriter oShows;
            oShows.WriteString(std::wstring(L"<p:custShowLst>"));
            for (size_t i = 0; i < oSettings.namedShows.size(); ++i)
            {
                oShows.WriteString(std::wstring(L"<p:custShow name=\""));
                oShows.WriteStringXML(oSettings.namedShows[i].name);
                oShows.WriteString(L"\" id=\"" + std::to_wstring(i) + L"\"><p:sldLst>");
                for (unsigned int nSlide : oSettings.namedShows[i].slides)
                {
                    const auto rel = mapSlideRels.find(nSlide);
                    if (rel != mapSlideRels.end())
                        oShows.WriteString(L"<p:sld r:id=\"rId" + std::to_wstring(rel->second) + L"\"/>");
                }
                oShows.WriteString(std::wstring(L"</p:sldLst></p:custShow>"));
            }
            oShows.WriteString(std::wstring(L"</p:custShowLst>"));
            strPres += oShows.GetData();
        }
        strPres += strDefaultTextStyle;
        const std::wstring strGuides = oSettings.GetGuideExtension();
        if (!strGuides.empty())
            strPres += L"<p:extLst>" + strGuides + L"</p:extLst>";
        strPres += L"</p:presentation>";

        oFile.CreateFileW(m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"presentation.xml");
        oFile.WriteStringUTF8(strPres);
        oFile.CloseFile();
    }

    void CPPTXWriter::WriteAll()
    {
        std::wstring strPptDirectory = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR;

        NSDirectory::CreateDirectory(strPptDirectory + L"theme");
        NSDirectory::CreateDirectory(strPptDirectory + L"slideMasters");
        NSDirectory::CreateDirectory(strPptDirectory + L"slideMasters" + FILE_SEPARATOR_STR + L"_rels");
        NSDirectory::CreateDirectory(strPptDirectory + L"slideLayouts");
        NSDirectory::CreateDirectory(strPptDirectory + L"slideLayouts" + FILE_SEPARATOR_STR + L"_rels");
        NSDirectory::CreateDirectory(strPptDirectory + L"slides");
        NSDirectory::CreateDirectory(strPptDirectory + L"slides" + FILE_SEPARATOR_STR + L"_rels");

        if (m_pDocument->m_pHandoutMaster)
        {
            NSDirectory::CreateDirectory(strPptDirectory + L"handoutMasters");
            NSDirectory::CreateDirectory(strPptDirectory + L"handoutMasters" + FILE_SEPARATOR_STR + L"_rels");
        }
        if (m_pDocument->m_pNotesMaster)
        {
            NSDirectory::CreateDirectory(strPptDirectory + L"notesMasters");
            NSDirectory::CreateDirectory(strPptDirectory + L"notesMasters" + FILE_SEPARATOR_STR + L"_rels");
        }
        if (!m_pDocument->m_arNotes.empty())
        {
            NSDirectory::CreateDirectory(strPptDirectory + L"notesSlides");
            NSDirectory::CreateDirectory(strPptDirectory + L"notesSlides" + FILE_SEPARATOR_STR + L"_rels");
        }
        WriteThemes();

        WriteSlides();
        WriteNotes();
        WriteComments();
        m_pShapeWriter->SetRelsGenerator(nullptr);
    }

    // todo reforming and refactoring!
    void CPPTXWriter::WriteThemes()
    {
        int nStartLayout = 0, nIndexTheme = 0;

        for (size_t i = 0; i < m_pDocument->m_arThemes.size(); i++)
        {
            m_pShapeWriter->m_pTheme = m_pDocument->m_arThemes[i].get();
            WriteTheme(m_pDocument->m_arThemes[i], nIndexTheme, nStartLayout);
            m_pShapeWriter->m_pTheme = nullptr;
        }

        WriteTheme(m_pDocument->m_pNotesMaster, nIndexTheme, nStartLayout);
        WriteTheme(m_pDocument->m_pHandoutMaster, nIndexTheme, nStartLayout);
    }

    // the parts that the old records don't have are the defaults
    void CPPTXWriter::WriteGeneratedTheme(CThemePtr pTheme, const std::wstring& strThemeFile)
    {
        CStringWriter oStringWriter;

        oStringWriter.WriteString(std::wstring(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\" ?><a:theme xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" name=\""));
        oStringWriter.WriteStringXML(pTheme->m_sThemeName);
        oStringWriter.WriteString(std::wstring(L"\"><a:themeElements>"));

        WriteColorScheme(oStringWriter, L"Default", pTheme->m_arColorScheme);

        if (!pTheme->m_arFonts.empty())
        {
            oStringWriter.WriteString(std::wstring(L"<a:fontScheme name=\"default\"><a:majorFont><a:latin typeface=\""));
            oStringWriter.WriteStringXML(pTheme->m_arFonts[0].Name);
            oStringWriter.WriteString(std::wstring(L"\"/><a:ea typeface=\"\"/><a:cs typeface=\"\"/></a:majorFont>"));

            oStringWriter.WriteString(std::wstring(L"<a:minorFont><a:latin typeface=\""));

            if (pTheme->m_arFonts.size() > 1)	oStringWriter.WriteStringXML(pTheme->m_arFonts[1].Name);
            else                                oStringWriter.WriteStringXML(pTheme->m_arFonts[0].Name);
        }
        else
            oStringWriter.WriteString(L"<a:fontScheme name=\"default\"><a:majorFont><a:latin typeface=\"Arial\"/><a:ea typeface=\"\"/><a:cs typeface=\"\"/></a:majorFont><a:minorFont><a:latin typeface=\"Arial");

        oStringWriter.WriteString(std::wstring(L"\"/><a:ea typeface=\"\"/><a:cs typeface=\"\"/></a:minorFont>"));
        oStringWriter.WriteString(std::wstring(L"</a:fontScheme>"));

        oStringWriter.WriteString(std::wstring(L"<a:fmtScheme name=\"Default\">\
                                           <a:fillStyleLst><a:solidFill><a:schemeClr val=\"phClr\"/></a:solidFill><a:gradFill rotWithShape=\"1\"><a:gsLst><a:gs pos=\"0\"><a:schemeClr val=\"phClr\">\
            <a:tint val=\"50000\"/><a:satMod val=\"300000\"/></a:schemeClr></a:gs><a:gs pos=\"35000\"><a:schemeClr val=\"phClr\"><a:tint val=\"37000\"/>\
            <a:satMod val=\"300000\"/></a:schemeClr></a:gs><a:gs pos=\"100000\"><a:schemeClr val=\"phClr\"><a:tint val=\"15000\"/><a:satMod val=\"350000\"/>\
            </a:schemeClr></a:gs></a:gsLst><a:lin ang=\"16200000\" scaled=\"1\"/></a:gradFill><a:gradFill rotWithShape=\"1\"><a:gsLst><a:gs pos=\"0\">\
            <a:schemeClr val=\"phClr\"><a:shade val=\"51000\"/><a:satMod val=\"130000\"/></a:schemeClr></a:gs><a:gs pos=\"80000\"><a:schemeClr val=\"phClr\">\
            <a:shade val=\"93000\"/><a:satMod val=\"130000\"/></a:schemeClr></a:gs><a:gs pos=\"100000\"><a:schemeClr val=\"phClr\"><a:shade val=\"94000\"/>\
            <a:satMod val=\"135000\"/></a:schemeClr></a:gs></a:gsLst><a:lin ang=\"16200000\" scaled=\"0\"/></a:gradFill></a:fillStyleLst><a:lnStyleLst>\
            <a:ln w=\"9525\" cap=\"flat\" cmpd=\"sng\" algn=\"ctr\"><a:solidFill><a:schemeClr val=\"phClr\"><a:shade val=\"95000\"/><a:satMod val=\"105000\"/>\
            </a:schemeClr></a:solidFill><a:prstDash val=\"solid\"/></a:ln><a:ln w=\"25400\" cap=\"flat\" cmpd=\"sng\" algn=\"ctr\"><a:solidFill>\
            <a:schemeClr val=\"phClr\"/></a:solidFill><a:prstDash val=\"solid\"/></a:ln><a:ln w=\"38100\" cap=\"flat\" cmpd=\"sng\" algn=\"ctr\">\
            <a:solidFill><a:schemeClr val=\"phClr\"/></a:solidFill><a:prstDash val=\"solid\"/></a:ln></a:lnStyleLst><a:effectStyleLst><a:effectStyle><a:effectLst>\
            <a:outerShdw blurRad=\"40000\" dist=\"20000\" dir=\"5400000\" rotWithShape=\"0\"><a:srgbClr val=\"000000\"><a:alpha val=\"38000\"/></a:srgbClr>\
            </a:outerShdw></a:effectLst></a:effectStyle><a:effectStyle><a:effectLst><a:outerShdw blurRad=\"40000\" dist=\"23000\" dir=\"5400000\" rotWithShape=\"0\">\
            <a:srgbClr val=\"000000\"><a:alpha val=\"35000\"/></a:srgbClr></a:outerShdw></a:effectLst></a:effectStyle><a:effectStyle><a:effectLst>\
            <a:outerShdw blurRad=\"40000\" dist=\"23000\" dir=\"5400000\" rotWithShape=\"0\"><a:srgbClr val=\"000000\"><a:alpha val=\"35000\"/></a:srgbClr>\
            </a:outerShdw></a:effectLst><a:scene3d><a:camera prst=\"orthographicFront\"><a:rot lat=\"0\" lon=\"0\" rev=\"0\"/></a:camera>\
            <a:lightRig rig=\"threePt\" dir=\"t\"><a:rot lat=\"0\" lon=\"0\" rev=\"1200000\"/></a:lightRig></a:scene3d><a:sp3d><a:bevelT w=\"63500\" h=\"25400\"/>\
            </a:sp3d></a:effectStyle></a:effectStyleLst><a:bgFillStyleLst><a:solidFill><a:schemeClr val=\"phClr\"/></a:solidFill><a:gradFill rotWithShape=\"1\">\
            <a:gsLst><a:gs pos=\"0\"><a:schemeClr val=\"phClr\"><a:tint val=\"40000\"/><a:satMod val=\"350000\"/></a:schemeClr></a:gs><a:gs pos=\"40000\">\
            <a:schemeClr val=\"phClr\"><a:tint val=\"45000\"/><a:shade val=\"99000\"/><a:satMod val=\"350000\"/></a:schemeClr></a:gs><a:gs pos=\"100000\">\
            <a:schemeClr val=\"phClr\"><a:shade val=\"20000\"/><a:satMod val=\"255000\"/></a:schemeClr></a:gs></a:gsLst><a:path path=\"circle\">\
            <a:fillToRect l=\"50000\" t=\"-80000\" r=\"50000\" b=\"180000\"/></a:path></a:gradFill><a:gradFill rotWithShape=\"1\"><a:gsLst><a:gs pos=\"0\">\
            <a:schemeClr val=\"phClr\"><a:tint val=\"80000\"/><a:satMod val=\"300000\"/></a:schemeClr></a:gs><a:gs pos=\"100000\"><a:schemeClr val=\"phClr\">\
            <a:shade val=\"30000\"/><a:satMod val=\"200000\"/></a:schemeClr></a:gs></a:gsLst><a:path path=\"circle\">\
            <a:fillToRect l=\"50000\" t=\"50000\" r=\"50000\" b=\"50000\"/></a:path></a:gradFill></a:bgFillStyleLst></a:fmtScheme>"));

        oStringWriter.WriteString(std::wstring(L"</a:themeElements><a:objectDefaults/>"));

        if (pTheme->m_arExtraColorScheme.size())
        {
            oStringWriter.WriteString(std::wstring(L"<a:extraClrSchemeLst>"));

            for (size_t i = 0; i < pTheme->m_arExtraColorScheme.size(); i++)
            {
                std::wstring str = L" " + std::to_wstring(i + 1);
                WriteColorScheme(oStringWriter, pTheme->m_sThemeName + str, pTheme->m_arExtraColorScheme[i], true); //extra
            }

            oStringWriter.WriteString(std::wstring(L"</a:extraClrSchemeLst>"));
        }
        else
            oStringWriter.WriteString(std::wstring(L"<a:extraClrSchemeLst/>"));

        oStringWriter.WriteString(std::wstring(L"</a:theme>"));

        NSFile::CFileBinary oFile;
        oFile.CreateFileW(strThemeFile);
        oFile.WriteStringUTF8(oStringWriter.GetData());
        oFile.CloseFile();
    }

    void CPPTXWriter::WriteTheme(CThemePtr pTheme, int& nIndexTheme, int& nStartLayout)
    {
        if (!pTheme) return;
        m_pShapeWriter->SetModernTheme(pTheme.get());

        std::wstring strPptDirectory = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR;

        std::wstring strThemeFile = L"theme" + std::to_wstring(nIndexTheme + 1) + L".xml";
        strThemeFile = strPptDirectory + L"theme" + FILE_SEPARATOR_STR + strThemeFile;

        NSFile::CFileBinary oFile;
        if (pTheme->m_oRoundTripTheme.empty())
            WriteGeneratedTheme(pTheme, strThemeFile);
        else
        {
            CRelsGenerator oThemeRels(&m_oManager);
            oThemeRels.StartTheme();
            const std::wstring strTheme = pTheme->m_oRoundTripTheme.GetXml([&oThemeRels](const std::wstring& image) { return oThemeRels.WriteImage(image); });
            oThemeRels.CloseRels();

            oFile.CreateFileW(strThemeFile);
            oFile.WriteStringUTF8(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>" + strTheme);
            oFile.CloseFile();

            if (!pTheme->m_oRoundTripTheme.images.empty())
            {
                const std::wstring strRelsDirectory = strPptDirectory + L"theme" + FILE_SEPARATOR_STR + L"_rels";
                NSDirectory::CreateDirectory(strRelsDirectory);
                oThemeRels.SaveRels(strRelsDirectory + FILE_SEPARATOR_STR + L"theme" + std::to_wstring(nIndexTheme + 1) + L".xml.rels");
            }
        }

        CRelsGenerator oRels(&m_oManager);
        int nCountLayouts = (int)pTheme->m_arLayouts.size();
        oRels.StartMaster(nIndexTheme, nStartLayout, nCountLayouts);

        CStringWriter oWriter;
        oWriter.WriteString(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\" ?>");

        if (pTheme->m_eType == typeMaster)
        {
            oWriter.WriteString(L"<p:sldMaster xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\">");
        }
        else if (pTheme->m_eType == typeNotesMaster)
        {
            oWriter.WriteString(L"<p:notesMaster xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\">");
        }
        else if (pTheme->m_eType == typeHandoutMaster)
        {
            oWriter.WriteString(L"<p:handoutMaster xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\">");
        }
        oWriter.WriteString(L"<p:cSld>");

        if (pTheme->m_bIsBackground)
        {
            WriteBackground(oWriter, oRels, pTheme->m_oBackground);
        }
        oWriter.WriteString(L"<p:spTree><p:nvGrpSpPr><p:cNvPr id=\"1\" name=\"\"/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr>\
                        <a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"0\" cy=\"0\"/><a:chOff x=\"0\" y=\"0\"/><a:chExt cx=\"0\" cy=\"0\"/></a:xfrm></p:grpSpPr>");

        CGroupElement* pGroupElement = !pTheme->m_arElements.empty() ? dynamic_cast<CGroupElement*>(pTheme->m_arElements[0].get()) : nullptr;

        size_t start_index = 0;
        if (pGroupElement)
        {
            for (size_t i = 0; i < pGroupElement->m_pChildElements.size(); ++i)
            {
                if (isBodyPlaceholder(pGroupElement->m_pChildElements[i]->m_lPlaceholderType))
                    pGroupElement->m_pChildElements[i]->m_lPlaceholderType = 100; //body type to register !!

                //if (pGroupElement->m_pChildElements[i]->m_bAnchorEnabled == false &&
                //	pGroupElement->m_pChildElements[i]->m_bChildAnchorEnabled == false)
                //	continue;

                //if (pTheme->m_eType == typeNotesMaster)
                //{
                //	pGroupElement->m_pChildElements[i]->m_lPlaceholderID = -1;
                //}
                //else if (pTheme->m_eType == typeHandoutMaster)
                //{
                //	pGroupElement->m_pChildElements[i]->m_lPlaceholderID = -1;
                //	pGroupElement->m_pChildElements[i]->m_lPlaceholderSizePreset = -1;
                //}
                WriteElement(oWriter, oRels, pGroupElement->m_pChildElements[i]);
            }

            start_index = 1;
        }

        for (size_t i = start_index; i < pTheme->m_arElements.size(); ++i)
        {
            if (isBodyPlaceholder(pTheme->m_arElements[i]->m_lPlaceholderType))
                pTheme->m_arElements[i]->m_lPlaceholderType = 100; //body type to register !!

            //if (pTheme->m_arElements[i]->m_bAnchorEnabled == false &&
            //	pTheme->m_arElements[i]->m_bChildAnchorEnabled == false)
            //	continue;

            //if (pTheme->m_eType == typeNotesMaster)
            //{
            //	pTheme->m_arElements[i]->m_lPlaceholderID = -1;
            //}
            //else if (pTheme->m_eType == typeHandoutMaster)
            //{
            //	pTheme->m_arElements[i]->m_lPlaceholderID = -1;
            //	pTheme->m_arElements[i]->m_lPlaceholderSizePreset = -1;
            //}

            WriteElement(oWriter, oRels, pTheme->m_arElements[i]);
        }

        oWriter.WriteString(std::wstring(L"</p:spTree></p:cSld>"));

        std::wstring strOverrideColorScheme = L"<p:clrMap bg1=\"lt1\" tx1=\"dk1\" bg2=\"lt2\" tx2=\"dk2\" accent1=\"accent1\" accent2=\"accent2\" accent3=\"accent3\" accent4=\"accent4\" accent5=\"accent5\" accent6=\"accent6\" hlink=\"hlink\" folHlink=\"folHlink\"/>";
        oWriter.WriteString(pTheme->m_sRoundTripClrMap.empty() ? strOverrideColorScheme : pTheme->m_sRoundTripClrMap);

        if (pTheme->m_eType == typeMaster)
        {
            oWriter.WriteString(std::wstring(L"<p:sldLayoutIdLst>"));

            for (int nIndexLayout = 0; nIndexLayout < nCountLayouts; ++nIndexLayout)
            {
                oWriter.WriteString(L"<p:sldLayoutId id=\"" + std::to_wstring(0x80000000 + nIndexTheme + 1 + nStartLayout + nIndexLayout) + L"\" r:id=\"rId" + std::to_wstring(nIndexLayout + 1) + L"\"/>");

                WriteLayout(pTheme->m_arLayouts[nIndexLayout], nIndexLayout, nStartLayout, nIndexTheme);
            }

            oWriter.WriteString(std::wstring(L"</p:sldLayoutIdLst>"));
        }

        if (pTheme->m_nHeaderFooterDefaults >= 0)
        {
            oWriter.WriteString(std::wstring(L"<p:hf"));
            if (!(pTheme->m_nHeaderFooterDefaults & 8)) oWriter.WriteString(std::wstring(L" sldNum=\"0\""));
            if (!(pTheme->m_nHeaderFooterDefaults & 4)) oWriter.WriteString(std::wstring(L" hdr=\"0\""));
            if (!(pTheme->m_nHeaderFooterDefaults & 2)) oWriter.WriteString(std::wstring(L" ftr=\"0\""));
            if (!(pTheme->m_nHeaderFooterDefaults & 1)) oWriter.WriteString(std::wstring(L" dt=\"0\""));
            oWriter.WriteString(std::wstring(L"/>"));
        }
        else if (pTheme->m_bHasDate || pTheme->m_bHasFooter || pTheme->m_bHasSlideNumber)
        {
            oWriter.WriteString(std::wstring(L"<p:hf"));
            if (!pTheme->m_bHasDate)		oWriter.WriteString(std::wstring(L" dt=\"0\""));
            if (!pTheme->m_bHasSlideNumber) oWriter.WriteString(std::wstring(L" sldNum=\"0\""));
            oWriter.WriteString(std::wstring(L" hdr=\"0\""));
            if (!pTheme->m_bHasFooter)		oWriter.WriteString(std::wstring(L" ftr=\"0\""));
            oWriter.WriteString(std::wstring(L"/>"));
        }
        CStylesWriter styleWriter;
        styleWriter.m_pTheme = pTheme.get();

        if (!pTheme->m_oRoundTripStyles.empty() && pTheme->m_eType == typeMaster)
        {
            oWriter.WriteString(pTheme->m_oRoundTripStyles.GetXml([&oRels](const std::wstring& image) { return oRels.WriteImage(image); }));
        }
        else if (!pTheme->m_oRoundTripStyles.empty() && pTheme->m_eType == typeNotesMaster)
        {
            // the notes only have a style for the body
            const std::wstring strStyles = pTheme->m_oRoundTripStyles.GetXml([&oRels](const std::wstring& image) { return oRels.WriteImage(image); });
            const std::wstring strStart = L"<p:bodyStyle>";
            const size_t nStart = strStyles.find(strStart);
            const size_t nEnd = strStyles.find(L"</p:bodyStyle>");
            if (nStart != std::wstring::npos && nEnd != std::wstring::npos && nStart < nEnd)
                oWriter.WriteString(L"<p:notesStyle>" + strStyles.substr(nStart + strStart.length(), nEnd - nStart - strStart.length()) + L"</p:notesStyle>");
        }
        else if (pTheme->m_eType == typeMaster)
        {
            oWriter.WriteString(std::wstring(L"<p:txStyles>"));

            oWriter.WriteString(std::wstring(L"<p:titleStyle>"));
            styleWriter.ConvertStyles(pTheme->m_pStyles[1], oWriter, 9);
            oWriter.WriteString(std::wstring(L"</p:titleStyle>"));

            oWriter.WriteString(std::wstring(L"<p:bodyStyle>"));
            styleWriter.ConvertStyles(pTheme->m_pStyles[2], oWriter, 9);
            oWriter.WriteString(std::wstring(L"</p:bodyStyle>"));

            oWriter.WriteString(std::wstring(L"<p:otherStyle>"));
            styleWriter.ConvertStyles(pTheme->m_pStyles[3], oWriter, 9);
            oWriter.WriteString(std::wstring(L"</p:otherStyle>"));

            oWriter.WriteString(std::wstring(L"</p:txStyles>"));
        }
        else if (pTheme->m_eType == typeNotesMaster)
        {
            oWriter.WriteString(std::wstring(L"<p:notesStyle>"));
            styleWriter.ConvertStyles(pTheme->m_pStyles[1], oWriter, 9);
            oWriter.WriteString(std::wstring(L"</p:notesStyle>"));
        }

        std::wstring strSlideMasterFile;
        std::wstring strSlideMasterRelsFile;
        if (pTheme->m_eType == typeMaster)
        {
            oWriter.WriteString(std::wstring(L"</p:sldMaster>"));

            strSlideMasterFile = L"slideMaster" + std::to_wstring(nIndexTheme + 1) + L".xml";
            strSlideMasterFile = strPptDirectory + L"slideMasters" + FILE_SEPARATOR_STR + strSlideMasterFile;

            strSlideMasterRelsFile = L"slideMaster" + std::to_wstring(nIndexTheme + 1) + L".xml.rels";
            strSlideMasterRelsFile = strPptDirectory + L"slideMasters" + FILE_SEPARATOR_STR + L"_rels" + FILE_SEPARATOR_STR + strSlideMasterRelsFile;
        }
        else if (pTheme->m_eType == typeNotesMaster)
        {
            oWriter.WriteString(std::wstring(L"</p:notesMaster>"));

            strSlideMasterFile = L"notesMaster1.xml";
            strSlideMasterFile = strPptDirectory + L"notesMasters" + FILE_SEPARATOR_STR + strSlideMasterFile;

            strSlideMasterRelsFile = L"notesMaster1.xml.rels";
            strSlideMasterRelsFile = strPptDirectory + L"notesMasters" + FILE_SEPARATOR_STR + L"_rels" + FILE_SEPARATOR_STR + strSlideMasterRelsFile;
        }
        else if (pTheme->m_eType == typeHandoutMaster)
        {
            oWriter.WriteString(std::wstring(L"</p:handoutMaster>"));

            strSlideMasterFile = L"handoutMaster1.xml";
            strSlideMasterFile = strPptDirectory + L"handoutMasters" + FILE_SEPARATOR_STR + strSlideMasterFile;

            strSlideMasterRelsFile = L"handoutMaster1.xml.rels";
            strSlideMasterRelsFile = strPptDirectory + L"handoutMasters" + FILE_SEPARATOR_STR + L"_rels" + FILE_SEPARATOR_STR + strSlideMasterRelsFile;
        }
        oFile.CreateFileW(strSlideMasterFile);
        std::wstring strMaster = oWriter.GetData();
        oFile.WriteStringUTF8(strMaster);
        oFile.CloseFile();

        oRels.CloseRels();
        oRels.SaveRels(strSlideMasterRelsFile);

        nStartLayout += nCountLayouts;
        nIndexTheme++;
    }

    void CPPTXWriter::WriteColorScheme(CStringWriter& oStringWriter, const std::wstring& name, const std::vector<CColor>& colors, bool extra)
    {
        if (colors.size() < 1)
        {
            oStringWriter.WriteString(L"<a:clrScheme name=\"Default\"><a:dk1><a:sysClr val=\"windowText\" lastClr=\"000000\"/>\
                                  </a:dk1><a:lt1><a:sysClr val=\"window\" lastClr=\"FFFFFF\"/></a:lt1><a:dk2><a:srgbClr val=\"1F497D\"/></a:dk2><a:lt2>\
                <a:srgbClr val=\"EEECE1\"/></a:lt2><a:accent1><a:srgbClr val=\"4F81BD\"/></a:accent1><a:accent2><a:srgbClr val=\"C0504D\"/>\
                </a:accent2><a:accent3><a:srgbClr val=\"9BBB59\"/></a:accent3><a:accent4><a:srgbClr val=\"8064A2\"/></a:accent4><a:accent5>\
                <a:srgbClr val=\"4BACC6\"/></a:accent5><a:accent6><a:srgbClr val=\"F79646\"/></a:accent6><a:hlink><a:srgbClr val=\"0000FF\"/>\
                </a:hlink><a:folHlink><a:srgbClr val=\"800080\"/></a:folHlink></a:clrScheme>");
            return;
        }

        if (extra)
            oStringWriter.WriteString(L"<a:extraClrScheme>");

        oStringWriter.WriteString(L"<a:clrScheme name=\"");

        oStringWriter.WriteStringXML(name);
        oStringWriter.WriteString(L"\">");

        oStringWriter.WriteString(L"<a:dk1><a:srgbClr val=\"" + XmlUtils::ToString(colors[14].GetLONG_RGB(), L"%06X") + L"\"/></a:dk1>");

        oStringWriter.WriteString(L"<a:lt1><a:srgbClr val=\"" + XmlUtils::ToString(colors[13].GetLONG_RGB(), L"%06X") + L"\"/></a:lt1>");

        oStringWriter.WriteString(L"<a:dk2><a:srgbClr val=\"" + XmlUtils::ToString(colors[16].GetLONG_RGB(), L"%06X") + L"\"/></a:dk2>");

        oStringWriter.WriteString(L"<a:lt2><a:srgbClr val=\"" + XmlUtils::ToString(colors[15].GetLONG_RGB(), L"%06X") + L"\"/></a:lt2>");

        oStringWriter.WriteString(L"<a:accent1><a:srgbClr val=\"" + XmlUtils::ToString(colors[5].GetLONG_RGB(), L"%06X") + L"\"/></a:accent1>");

        oStringWriter.WriteString(L"<a:accent2><a:srgbClr val=\"" + XmlUtils::ToString(colors[6].GetLONG_RGB(), L"%06X") + L"\"/></a:accent2>");

        oStringWriter.WriteString(L"<a:accent3><a:srgbClr val=\"" + XmlUtils::ToString(colors[7].GetLONG_RGB(), L"%06X") + L"\"/></a:accent3>");

        oStringWriter.WriteString(L"<a:accent4><a:srgbClr val=\"" + XmlUtils::ToString(colors[8].GetLONG_RGB(), L"%06X") + L"\"/></a:accent4>");

        oStringWriter.WriteString(L"<a:accent5><a:srgbClr val=\"" + XmlUtils::ToString(colors[9].GetLONG_RGB(), L"%06X") + L"\"/></a:accent5>");

        oStringWriter.WriteString(L"<a:accent6><a:srgbClr val=\"" + XmlUtils::ToString(colors[10].GetLONG_RGB(), L"%06X") + L"\"/></a:accent6>");

        oStringWriter.WriteString(L"<a:hlink><a:srgbClr val=\"" + XmlUtils::ToString(colors[11].GetLONG_RGB(), L"%06X") + L"\"/></a:hlink>");

        oStringWriter.WriteString(L"<a:folHlink><a:srgbClr val=\"" + XmlUtils::ToString(colors[12].GetLONG_RGB(), L"%06X") + L"\"/></a:folHlink>");

        oStringWriter.WriteString(L"</a:clrScheme>");
        if (extra)
        {
            oStringWriter.WriteString(L"<a:clrMap bg1=\"lt1\" tx1=\"dk1\" bg2=\"lt2\" tx2=\"dk2\" accent1=\"accent1\" \
                                  accent2=\"accent2\" accent3=\"accent3\" accent4=\"accent4\" accent5=\"accent5\" accent6=\"accent6\" hlink=\"hlink\" folHlink=\"folHlink\"/>");
            oStringWriter.WriteString(L"</a:extraClrScheme>");
        }
    }

    // The old format stores a copy of the background of the master in each layout
    static bool IsSameBackground(const CBrush& oBrush1, const CBrush& oBrush2)
    {
        const auto isSameColor = [](const CColor& oColor1, const CColor& oColor2)
        {
            return oColor1.GetLONG_RGB() == oColor2.GetLONG_RGB() && oColor1.m_lSchemeIndex == oColor2.m_lSchemeIndex;
        };
        return oBrush1.Type == oBrush2.Type && isSameColor(oBrush1.Color1, oBrush2.Color1) && isSameColor(oBrush1.Color2, oBrush2.Color2) &&
               oBrush1.Alpha1 == oBrush2.Alpha1 && oBrush1.Alpha2 == oBrush2.Alpha2 && oBrush1.TexturePath == oBrush2.TexturePath &&
               oBrush1.TextureMode == oBrush2.TextureMode && oBrush1.LinearAngle == oBrush2.LinearAngle && oBrush1.Focus == oBrush2.Focus &&
               oBrush1.ColorsPosition.size() == oBrush2.ColorsPosition.size() &&
               std::equal(oBrush1.ColorsPosition.begin(), oBrush1.ColorsPosition.end(), oBrush2.ColorsPosition.begin(),
                          [&isSameColor](const std::pair<CColor, double>& oStop1, const std::pair<CColor, double>& oStop2)
                          {
                              return isSameColor(oStop1.first, oStop2.first) && oStop1.second == oStop2.second;
                          });
    }

    void CPPTXWriter::WriteBackground(CStringWriter& oWriter, CRelsGenerator& oRels, CBrush& oBackground)
    {
        m_pShapeWriter->SetRelsGenerator(&oRels);
        std::wstring sBg = m_pShapeWriter->ConvertBrush(oBackground);

        if (!sBg.empty())
        {
            oWriter.WriteString(std::wstring(L"<p:bg><p:bgPr>"));
            oWriter.WriteString(sBg);
            oWriter.WriteString(std::wstring(L"</p:bgPr></p:bg>"));
        }
    }
    void CPPTXWriter::WriteGroup(CStringWriter& oWriter, CRelsGenerator& oRels, CElementPtr pElement, CLayout* pLayout)
    {
        CGroupElement* pGroupElement = dynamic_cast<CGroupElement*>(pElement.get());

        m_pShapeWriter->SetElement(pElement);
        oWriter.WriteString(m_pShapeWriter->ConvertGroup());

        for (size_t i = 0; i < pGroupElement->m_pChildElements.size(); i++)
        {
            WriteElement(oWriter, oRels, pGroupElement->m_pChildElements[i], pLayout);
        }
        oWriter.WriteString(L"</p:grpSp>");
    }
    void CPPTXWriter::WriteTable(CStringWriter& oWriter, CRelsGenerator& oRels, CElementPtr pElement, CLayout*  /*pLayout*/)
    {
        CTableElement* pTableElement = dynamic_cast<CTableElement*>(pElement.get());


        PPTX::Logic::GraphicFrame gf;
        TableWriter table(pTableElement, &oRels);
        if (pTableElement->m_xmlRawData.empty() || !table.isModernTableCurrent())
        {
            table.Convert(gf);
            oWriter.WriteString(gf.toXML());
        }
        else
        {
            oWriter.WriteString(table.getXmlForGraphicFrame(pElement->m_lID, pElement->m_lPlaceholderID));
        }
    }

    void CPPTXWriter::WriteElement(CStringWriter& oWriter, CRelsGenerator& oRels, CElementPtr pElement, CLayout* pLayout)
    {
        if (!pElement) return;


        CTableElement* pTableElement = dynamic_cast<CTableElement*>(pElement.get());
        if (pTableElement)
        {
            return WriteTable(oWriter, oRels, pElement, pLayout);
        }

        CGroupElement* pGroupElement = dynamic_cast<CGroupElement*>(pElement.get());
        if (pGroupElement)
        {
            return WriteGroup(oWriter, oRels, pElement, pLayout);
        }

        bool bObject = m_pShapeWriter->SetElement(pElement);

        if (bObject)
        {
            m_pShapeWriter->SetRelsGenerator(&oRels);

            if (nullptr != pLayout)
            {
                if (-1 != pElement->m_lPlaceholderType)
                {
                    size_t nCountElements = pLayout->m_arElements.size();
                    for (size_t nIndex = 0; nIndex < nCountElements; ++nIndex)
                    {
                        if ((pElement->m_lPlaceholderType == pLayout->m_arElements[nIndex]->m_lPlaceholderType) &&
                            (pElement->m_lPlaceholderID == pLayout->m_arElements[nIndex]->m_lPlaceholderID))
                        {
                            CElementPtr pElLayout = pLayout->m_arElements[nIndex];

                            bool bIsEqualTransform = ((pElement->m_dRotate == pElLayout->m_dRotate)
                                && (pElement->m_bFlipH == pElLayout->m_bFlipH) && (pElement->m_bFlipV == pElLayout->m_bFlipV));

                            if (bIsEqualTransform)
                            {
                                if (pElement->m_bAnchorEnabled == pElLayout->m_bAnchorEnabled && pElLayout->m_bAnchorEnabled)
                                {
                                    if (pElement->m_rcAnchor.IsEqual(pElLayout->m_rcAnchor, 0.5))
                                        pElement->m_bAnchorEnabled = false;
                                }
                                if (pElement->m_bChildAnchorEnabled == pElLayout->m_bChildAnchorEnabled && pElLayout->m_bChildAnchorEnabled)
                                {
                                    if (pElement->m_rcChildAnchor.IsEqual(pElLayout->m_rcChildAnchor, 0.5))
                                        pElement->m_bChildAnchorEnabled = false;
                                }
                            }

                            break;
                        }
                    }
                }
            }
            oWriter.WriteString(m_pShapeWriter->ConvertShape());
        }
    }

    void CPPTXWriter::WriteLayout(CLayoutPtr pLayout, int nIndexLayout, int nStartLayout, int nIndexTheme)
    {
        if (!pLayout) return;

        CStringWriter oWriter;

        CRelsGenerator oRels(&m_oManager);
        oRels.StartLayout(nIndexTheme);

        if (!pLayout->m_oRoundTripLayout.empty())
        {
            WriteRoundTripLayout(oWriter, oRels, pLayout, m_pDocument->m_arThemes[nIndexTheme]);
            SaveLayout(oWriter, oRels, nIndexLayout + nStartLayout + 1);
            return;
        }

        oWriter.WriteString(std::wstring(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"));

        oWriter.WriteString(std::wstring(L"<p:sldLayout xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\""));
        oWriter.WriteString(std::wstring(L" type=\"") + pLayout->m_strLayoutType + L"\"");
        oWriter.WriteString(std::wstring(L" showMasterSp=\"") + (pLayout->m_bShowMasterShapes ? L"1" : L"0"));
        oWriter.WriteString(std::wstring(L"\" preserve=\"1\"><p:cSld"));

        if (!pLayout->m_sName.empty())
            oWriter.WriteString(std::wstring(L" name=\"") + pLayout->m_sName + std::wstring(L"\""));
        oWriter.WriteString(std::wstring(L">"));

        const CThemePtr& pTheme = m_pDocument->m_arThemes[nIndexTheme];
        if (pLayout->m_bIsBackground && !(pTheme->m_bIsBackground && IsSameBackground(pLayout->m_oBackground, pTheme->m_oBackground)))
        {
            WriteBackground(oWriter, oRels, pLayout->m_oBackground);
        }

        std::wstring strElems = L"<p:spTree><p:nvGrpSpPr><p:cNvPr id=\"1\" name=\"\"/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr>\
                               <a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"0\" cy=\"0\"/><a:chOff x=\"0\" y=\"0\"/><a:chExt cx=\"0\" cy=\"0\"/></a:xfrm></p:grpSpPr>";
        oWriter.WriteString(strElems);

        size_t start_index = 0;

        if (pLayout->m_bIsTitleMaster)
        {
            CGroupElement* pGroupElement = (!pLayout->m_arElements.empty()) ? dynamic_cast<CGroupElement*>(pLayout->m_arElements[0].get()) : nullptr;

            if (pGroupElement)
            {
                for (size_t i = 0; i < pGroupElement->m_pChildElements.size(); ++i)
                {
                    WriteElement(oWriter, oRels, pGroupElement->m_pChildElements[i]);
                }

                start_index = 1;
            }
        }

        for (size_t i = start_index; i < pLayout->m_arElements.size(); ++i)
        {
            WriteElement(oWriter, oRels, pLayout->m_arElements[i]);
        }
        oWriter.WriteString(std::wstring(L"</p:spTree></p:cSld>"));

        oWriter.WriteString(std::wstring(L"<p:clrMapOvr><a:masterClrMapping/></p:clrMapOvr>"));
        oWriter.WriteString(std::wstring(L"</p:sldLayout>"));

        SaveLayout(oWriter, oRels, nIndexLayout + nStartLayout + 1);
    }

    void CPPTXWriter::SaveLayout(CStringWriter& oWriter, CRelsGenerator& oRels, int nNumber)
    {
        oRels.CloseRels();

        const std::wstring strFile = L"slideLayout" + std::to_wstring(nNumber) + L".xml";
        const std::wstring strFileLayoutPath = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"slideLayouts" + FILE_SEPARATOR_STR;

        NSFile::CFileBinary oFile;
        oFile.CreateFileW(strFileLayoutPath + strFile);
        oFile.WriteStringUTF8(oWriter.GetData());
        oFile.CloseFile();

        oRels.SaveRels(strFileLayoutPath + L"_rels" + FILE_SEPARATOR_STR + strFile + L".rels");
    }

    // The stored layout with the shapes that are only in the old records
    void CPPTXWriter::WriteRoundTripLayout(CStringWriter& oWriter, CRelsGenerator& oRels, CLayoutPtr pLayout, CThemePtr pTheme)
    {
        std::wstring strLayout = pLayout->m_oRoundTripLayout.GetXml([&oRels](const std::wstring& image) { return oRels.WriteImage(image); });

        std::vector<std::wstring> arNames = RoundTrip::GetShapeNames(strLayout);
        const std::set<std::wstring> names(arNames.begin(), arNames.end());

        unsigned int nNextId = 2;
        for (size_t pos = 0; (pos = strLayout.find(L"<p:cNvPr id=\"", pos)) != std::wstring::npos; pos += 13)
            nNextId = (std::max)(nNextId, (unsigned int)std::wcstoul(strLayout.c_str() + pos + 13, nullptr, 10) + 1);

        std::vector<CElementPtr> arElements = GetRootElements(pLayout->m_arElements);
        const std::vector<CElementPtr> arMasterElements = GetRootElements(pTheme->m_arElements);

        CStringWriter oShapes;
        for (CElementPtr& pElement : arElements)
        {
            if (!pElement || pElement->m_bIsBackground) continue;

            if (pElement->m_lPlaceholderType >= 0)
            {
                // the other placeholders are in the layout, a placeholder without a position wasn't in the file
                if (!pElement->m_pRoundTripPlaceholder) continue;

                bool bAsMaster = false;
                for (const CElementPtr& pMasterElement : arMasterElements)
                {
                    if (!pMasterElement || pMasterElement->m_lPlaceholderType != pElement->m_lPlaceholderType) continue;
                    bAsMaster = pMasterElement->m_dRotate == pElement->m_dRotate && pMasterElement->m_bFlipH == pElement->m_bFlipH &&
                                pMasterElement->m_bFlipV == pElement->m_bFlipV && pElement->m_bRoundTripAsMaster;
                    break;
                }
                if (bAsMaster)
                {
                    oShapes.WriteString(m_pShapeWriter->ConvertMasterPlaceholder(pElement, nNextId++));
                    continue;
                }
            }
            else if (names.find(pElement->m_sName) != names.end())
                continue;

            pElement->m_lID = nNextId++;
            WriteElement(oShapes, oRels, pElement);
        }

        const size_t nTreeEnd = strLayout.rfind(L"</p:spTree>");
        if (nTreeEnd != std::wstring::npos)
            strLayout.insert(nTreeEnd, oShapes.GetData());

        if (pLayout->m_bRoundTripBackground && strLayout.find(L"<p:bg>") == std::wstring::npos &&
            !(pTheme->m_bIsBackground && IsSameBackground(pLayout->m_oBackground, pTheme->m_oBackground)))
        {
            CStringWriter oBackground;
            WriteBackground(oBackground, oRels, pLayout->m_oBackground);
            const size_t nCommon = strLayout.find(L"<p:cSld");
            const size_t nCommonEnd = nCommon != std::wstring::npos ? strLayout.find(L'>', nCommon) : std::wstring::npos;
            if (nCommonEnd != std::wstring::npos)
                strLayout.insert(nCommonEnd + 1, oBackground.GetData());
        }
        oWriter.WriteString(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>" + strLayout);
    }

    std::vector<CElementPtr> CPPTXWriter::GetRootElements(const std::vector<CElementPtr>& arElements)
    {
        const CGroupElement* pGroupElement = !arElements.empty() ? dynamic_cast<const CGroupElement*>(arElements[0].get()) : nullptr;
        if (!pGroupElement)
            return arElements;

        std::vector<CElementPtr> arResult = pGroupElement->m_pChildElements;
        arResult.insert(arResult.end(), arElements.begin() + 1, arElements.end());
        return arResult;
    }

    void CPPTXWriter::WriteSlide(int nIndexSlide)
    {
        CStringWriter oWriter;
        CRelsGenerator oRels(&m_oManager);

        CSlide* pSlide = m_pDocument->m_arSlides[nIndexSlide];

        if (0 == pSlide->m_lThemeID)
            oRels.StartSlide(pSlide->m_lLayoutID, pSlide->m_lNotesID);
        else
        {
            int nLayout = pSlide->m_lLayoutID;
            for (int i = 0; i < pSlide->m_lThemeID; ++i)
            {
                nLayout += (int)m_pDocument->m_arThemes[i]->m_arLayouts.size();
            }

            oRels.StartSlide(nLayout, pSlide->m_lNotesID);
        }
        
        m_pShapeWriter->SetRelsGenerator(&oRels);
        const bool bTheme = 0 <= pSlide->m_lThemeID && pSlide->m_lThemeID < (int)m_pDocument->m_arThemes.size();
        m_pShapeWriter->SetModernTheme(bTheme ? m_pDocument->m_arThemes[pSlide->m_lThemeID].get() : nullptr, pSlide->m_sRoundTripClrMap);

        oWriter.WriteString(std::wstring(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"));
        oWriter.WriteString(std::wstring(L"<p:sld \
xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" \
xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" \
xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\" \
xmlns:mc=\"http://schemas.openxmlformats.org/markup-compatibility/2006\" \
xmlns:m=\"http://schemas.openxmlformats.org/officeDocument/2006/math\" \
xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\""));        
        
        if (!pSlide->m_bShowMasterShapes)
            oWriter.WriteString(std::wstring(L" showMasterSp=\"0\""));
        if (pSlide->m_bHidden)
            oWriter.WriteString(std::wstring(L" show=\"0\""));
        if (!pSlide->m_bShowMasterAnimation)
            oWriter.WriteString(std::wstring(L" showMasterPhAnim=\"0\""));
        oWriter.WriteString(std::wstring(L">"));

        oWriter.WriteString(std::wstring(L"<p:cSld"));

        if (!pSlide->m_sName.empty())
            oWriter.WriteString(std::wstring(L" name=\"") + pSlide->m_sName + std::wstring(L"\""));

        oWriter.WriteString(std::wstring(L">"));

        if (pSlide->m_bIsBackground)
        {
            WriteBackground(oWriter, oRels, pSlide->m_oBackground);
        }

        oWriter.WriteString(std::wstring(L"<p:spTree><p:nvGrpSpPr><p:cNvPr id=\"1\" name=\"\"/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr>\
                                     <a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"0\" cy=\"0\"/><a:chOff x=\"0\" y=\"0\"/><a:chExt cx=\"0\" cy=\"0\"/></a:xfrm></p:grpSpPr>"));

        CGroupElement* pGroupElement = !pSlide->m_arElements.empty() ? dynamic_cast<CGroupElement*>(pSlide->m_arElements[0].get()) : nullptr;

        size_t start_index = 0;

        if (pGroupElement)
        {
            for (size_t i = 0; i < pGroupElement->m_pChildElements.size(); ++i)
            {
                auto& element = pGroupElement->m_pChildElements[i];
                WriteElement(oWriter, oRels, element);
            }

            start_index = 1;
        }

        for (size_t i = start_index; i < pSlide->m_arElements.size(); ++i)
        {
            auto& element = pSlide->m_arElements[i];
            WriteElement(oWriter, oRels, element);
        }

        oWriter.WriteString(std::wstring(L"</p:spTree></p:cSld>"));

        if (pSlide->m_sRoundTripClrMap.empty())
            oWriter.WriteString(std::wstring(L"<p:clrMapOvr><a:masterClrMapping/></p:clrMapOvr>"));
        else
            oWriter.WriteString(L"<p:clrMapOvr>" + pSlide->m_sRoundTripClrMap + L"</p:clrMapOvr>");

        WriteTransition(oWriter, pSlide->m_oSlideShow);

        // TODO write new method and class for timing
        WriteTiming(oWriter, oRels, nIndexSlide);

        if (m_mapComments.find(nIndexSlide) != m_mapComments.end())
            oRels.WriteComments(nIndexSlide);

        oWriter.WriteString(std::wstring(L"</p:sld>"));




        oRels.CloseRels();

        std::wstring strXml = oWriter.GetData();
        std::wstring strFile = L"slide" + std::to_wstring(nIndexSlide + 1) + L".xml";
        std::wstring strFileSlidePath = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"slides" + FILE_SEPARATOR_STR;

        NSFile::CFileBinary oFile;
        oFile.CreateFileW(strFileSlidePath + strFile);
        oFile.WriteStringUTF8(strXml);
        oFile.CloseFile();

        strFile = L"slide" + std::to_wstring(nIndexSlide + 1) + L".xml.rels";
        oRels.SaveRels(strFileSlidePath + L"_rels" + FILE_SEPARATOR_STR + strFile);
    }

    void CPPTXWriter::RestoreTitles()
    {
        // The headings are in the language of the user, the slides are the last group that has their number
        const std::vector<std::wstring>* pTitles = nullptr;
        for (const auto& group : m_arTitlesOfParts)
        {
            if (!group.empty() && group.size() == m_pDocument->m_arSlides.size())
                pTitles = &group;
        }
        if (!pTitles)
            return;

        for (size_t i = 0; i < pTitles->size(); ++i)
        {
            const CSlide* pSlide = m_pDocument->m_arSlides[i];
            std::vector<CElementPtr> arElements = pSlide->m_arElements;
            for (size_t nElement = 0; nElement < arElements.size(); ++nElement)
            {
                const CElementPtr pElement = arElements[nElement];
                if (const CGroupElement* pGroup = dynamic_cast<const CGroupElement*>(pElement.get()))
                    arElements.insert(arElements.end(), pGroup->m_pChildElements.begin(), pGroup->m_pChildElements.end());

                CShapeElement* pShape = dynamic_cast<CShapeElement*>(pElement.get());
                if (!pShape || !pShape->m_pShape)
                    continue;
                const int nType = pShape->m_lPlaceholderType;
                if (PT_Title != nType && PT_CenterTitle != nType && PT_VerticalTitle != nType && PT_MasterTitle != nType && PT_MasterCenterTitle != nType)
                    continue;

                std::vector<CSpan*> arSpans;
                std::vector<std::wstring*> arTexts;
                for (CParagraph& paragraph : pShape->m_pShape->m_oText.m_arParagraphs)
                {
                    for (CSpan& span : paragraph.m_arSpans)
                    {
                        arSpans.push_back(&span);
                        arTexts.push_back(&span.m_strText);
                    }
                }
                if (!CTitleCase::Restore(arTexts, (*pTitles)[i]))
                    continue;

                // Text without own capitals follows the layout if that has them
                bool bLayoutCaps = false;
                if (0 <= pSlide->m_lThemeID && pSlide->m_lThemeID < (int)m_pDocument->m_arThemes.size())
                {
                    const auto& arLayouts = m_pDocument->m_arThemes[pSlide->m_lThemeID]->m_arLayouts;
                    if (0 <= pSlide->m_lLayoutID && pSlide->m_lLayoutID < (int)arLayouts.size())
                    {
                        const std::wstring& strLayout = arLayouts[pSlide->m_lLayoutID]->m_oRoundTripLayout.xml;
                        size_t nTitle = strLayout.find(L"type=\"title\"");
                        if (std::wstring::npos == nTitle)
                            nTitle = strLayout.find(L"type=\"ctrTitle\"");
                        const size_t nCaps = std::wstring::npos == nTitle ? nTitle : strLayout.find(L"cap=\"all\"", nTitle);
                        bLayoutCaps = std::wstring::npos != nCaps && nCaps < strLayout.find(L"</p:sp>", nTitle);
                    }
                }
                for (CSpan* pSpan : arSpans)
                    pSpan->m_bCaps = !bLayoutCaps;
                break;
            }
        }
    }

    // The old comments are in the tags of the slides, their authors in the tags of the document
    void CPPTXWriter::LoadComments()
    {
        m_arCommentAuthors.clear();
        m_mapComments.clear();
        if (!m_pUserInfo) return;

        if (const CRecordPP10DocBinaryTagExtension* pTags = GetDocumentTags<CRecordPP10DocBinaryTagExtension>(___PPT10))
        {
            for (const auto& author : pTags->m_arCommentAuthors)
            {
                CommentAuthor newAuthor;
                newAuthor.name = author.name;
                newAuthor.lastIndex = author.lastIndex;
                newAuthor.colorIndex = author.colorIndex;
                m_arCommentAuthors.push_back(newAuthor);
            }
        }
        const size_t nIndexAuthors = m_arCommentAuthors.size();
        std::vector<bool> arHasInitials(nIndexAuthors, false);

        for (size_t nSlide = 0; nSlide < m_pDocument->m_arSlides.size() && nSlide < m_pUserInfo->m_arrSlidesOrder.size(); ++nSlide)
        {
            const auto itSlide = m_pUserInfo->m_mapSlides.find(m_pUserInfo->m_arrSlidesOrder[nSlide]);
            if (itSlide == m_pUserInfo->m_mapSlides.end() || !itSlide->second || !itSlide->second->m_pSlideProgTagsContainer) continue;

            const auto* pTags = itSlide->second->m_pSlideProgTagsContainer->getPP10SlideBinaryTagExtension();
            if (!pTags) continue;

            CStringWriter oWriter;
            for (const CRecordComment10Container* pComment : pTags->m_arrRgComment10Container)
            {
                if (!pComment) continue;

                const std::wstring name = pComment->m_pCommentAuthorAtom ? pComment->m_pCommentAuthorAtom->m_sCommentAuthor : L"";
                const std::wstring initials = pComment->m_pCommentAuthorInitialsAtom ? pComment->m_pCommentAuthorInitialsAtom->m_sCommentAuthorInitials : L"";
                const CRecordComment10Atom& atom = pComment->m_oCommentAtom;

                size_t nAuthor = 0;
                for (; nAuthor < m_arCommentAuthors.size(); ++nAuthor)
                {
                    CommentAuthor& author = m_arCommentAuthors[nAuthor];
                    if (author.name != name) continue;
                    if (nAuthor < nIndexAuthors && !arHasInitials[nAuthor])
                    {
                        author.initials = initials;
                        arHasInitials[nAuthor] = true;
                    }
                    if (author.initials == initials) break;
                }
                if (nAuthor == m_arCommentAuthors.size())
                {
                    CommentAuthor author;
                    author.name = name;
                    author.initials = initials;
                    author.colorIndex = (int)nAuthor;
                    m_arCommentAuthors.push_back(author);
                }
                const int nIndex = (std::max)(0, (int)atom.m_nIndex);
                m_arCommentAuthors[nAuthor].lastIndex = (std::max)(m_arCommentAuthors[nAuthor].lastIndex, nIndex);

                oWriter.WriteString(L"<p:cm authorId=\"" + std::to_wstring(nAuthor + 1) + L"\"");

                const DateTimeStruct& date = atom.m_oDatetime;
                if (date.m_wYear > 0 && date.m_wMonth >= 1 && date.m_wMonth <= 12 && date.m_wDay >= 1 && date.m_wDay <= 31 &&
                    date.m_wHour < 24 && date.m_wMinute < 60 && date.m_wSecond < 60)
                {
                    wchar_t buffer[64] = {};
                    swprintf(buffer, 64, L"%04d-%02d-%02dT%02d:%02d:%02d", (int)date.m_wYear, (int)date.m_wMonth, (int)date.m_wDay,
                             (int)date.m_wHour, (int)date.m_wMinute, (int)date.m_wSecond);
                    std::wstring value(buffer);
                    if (date.m_wMilliseconds > 0 && date.m_wMilliseconds < 1000)
                    {
                        swprintf(buffer, 64, L".%03d", (int)date.m_wMilliseconds);
                        value += buffer;
                    }
                    oWriter.WriteString(L" dt=\"" + value + L"\"");
                }
                oWriter.WriteString(L" idx=\"" + std::to_wstring(nIndex) + L"\"><p:pos x=\"" + std::to_wstring((int)atom.m_oAnchor.m_x) +
                                    L"\" y=\"" + std::to_wstring((int)atom.m_oAnchor.m_y) + L"\"/><p:text>");

                std::wstring text = pComment->m_pCommentTextAtom ? pComment->m_pCommentTextAtom->m_sCommentText : L"";
                std::replace(text.begin(), text.end(), L'\r', L'\n');
                std::replace(text.begin(), text.end(), L'\v', L'\n');
                oWriter.WriteStringXML(text);
                oWriter.WriteString(std::wstring(L"</p:text></p:cm>"));
            }
            const std::wstring comments = oWriter.GetData();
            if (!comments.empty())
                m_mapComments[nSlide] = comments;
        }
    }

    void CPPTXWriter::WriteComments()
    {
        if (m_arCommentAuthors.empty()) return;

        const std::wstring strStart = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>";
        const std::wstring strNamespaces = L" xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\">";
        const std::wstring strPptDirectory = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR;

        CStringWriter oWriter;
        oWriter.WriteString(strStart + L"<p:cmAuthorLst" + strNamespaces);
        for (size_t i = 0; i < m_arCommentAuthors.size(); ++i)
        {
            const CommentAuthor& author = m_arCommentAuthors[i];
            oWriter.WriteString(L"<p:cmAuthor id=\"" + std::to_wstring(i + 1) + L"\" name=\"");
            oWriter.WriteStringXML(author.name);
            oWriter.WriteString(std::wstring(L"\" initials=\""));
            oWriter.WriteStringXML(author.initials);
            oWriter.WriteString(L"\" lastIdx=\"" + std::to_wstring((std::max)(0, author.lastIndex)) + L"\" clrIdx=\"" +
                                std::to_wstring((std::max)(0, author.colorIndex)) + L"\"/>");
        }
        oWriter.WriteString(std::wstring(L"</p:cmAuthorLst>"));

        NSFile::CFileBinary oFile;
        oFile.CreateFileW(strPptDirectory + L"commentAuthors.xml");
        oFile.WriteStringUTF8(oWriter.GetData());
        oFile.CloseFile();

        if (m_mapComments.empty()) return;

        NSDirectory::CreateDirectory(strPptDirectory + L"comments");
        for (const auto& comments : m_mapComments)
        {
            oFile.CreateFileW(strPptDirectory + L"comments" + FILE_SEPARATOR_STR + L"comment" + std::to_wstring(comments.first + 1) + L".xml");
            oFile.WriteStringUTF8(strStart + L"<p:cmLst" + strNamespaces + comments.second + L"</p:cmLst>");
            oFile.CloseFile();
        }
    }

    void CPPTXWriter::WriteTransition(CStringWriter& oWriter, CSlideShowInfo& oSSInfo)
    {
        Converter::Transition transitionConverter(oSSInfo, m_pShapeWriter->m_pRels);
        auto transition = transitionConverter.Convert();
        // nothing to write for a slide that changes on a click without an effect
        if (transition.base.is_init() || transition.sndAc.IsInit() || transition.advClick.IsInit() || transition.advTm.IsInit() || transition.spd.IsInit())
            oWriter.WriteString(transition.toXML());
    }

    void CPPTXWriter::WriteNotes(int nIndexNotes)
    {
        CStringWriter oWriter;
        CRelsGenerator oRels(&m_oManager);
        
        CSlide* pNotes = m_pDocument->m_arNotes[nIndexNotes];

        oRels.StartNotes(pNotes->m_lSlideID, m_pDocument->m_pNotesMaster != nullptr);
        
        m_pShapeWriter->SetRelsGenerator(&oRels);
        m_pShapeWriter->SetModernTheme(m_pDocument->m_pNotesMaster.get());

        oWriter.WriteString(std::wstring(L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"));
        oWriter.WriteString(std::wstring(L"<p:notes xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\" xmlns:p=\"http://schemas.openxmlformats.org/presentationml/2006/main\""));
        if (!pNotes->m_bShowMasterShapes)
            oWriter.WriteString(std::wstring(L" showMasterSp=\"0\""));
        oWriter.WriteString(std::wstring(L">"));

        oWriter.WriteString(std::wstring(L"<p:cSld>"));

        if (pNotes->m_bIsBackground)
        {
            WriteBackground(oWriter, oRels, pNotes->m_oBackground);
        }

        oWriter.WriteString(std::wstring(L"<p:spTree><p:nvGrpSpPr><p:cNvPr id=\"1\" name=\"\"/><p:cNvGrpSpPr/><p:nvPr/></p:nvGrpSpPr><p:grpSpPr>\
                                     <a:xfrm><a:off x=\"0\" y=\"0\"/><a:ext cx=\"0\" cy=\"0\"/><a:chOff x=\"0\" y=\"0\"/><a:chExt cx=\"0\" cy=\"0\"/></a:xfrm></p:grpSpPr>"));

        CGroupElement* pGroupElement = !pNotes->m_arElements.empty() ? dynamic_cast<CGroupElement*>(pNotes->m_arElements[0].get()) : nullptr;

        size_t start_index = 0;

        if (pGroupElement)
        {
            for (size_t i = 0; i < pGroupElement->m_pChildElements.size(); ++i)
            {
                WriteElement(oWriter, oRels, pGroupElement->m_pChildElements[i]);
            }

            start_index = 1;
        }

        for (size_t i = start_index; i < pNotes->m_arElements.size(); ++i)
        {
            WriteElement(oWriter, oRels, pNotes->m_arElements[i]);
        }

        oWriter.WriteString(std::wstring(L"</p:spTree></p:cSld>"));

        oWriter.WriteString(std::wstring(L"<p:clrMapOvr><a:masterClrMapping/></p:clrMapOvr>"));
        oWriter.WriteString(std::wstring(L"</p:notes>"));

        oRels.CloseRels();

        std::wstring strXml = oWriter.GetData();
        std::wstring strFile = L"notesSlide" + std::to_wstring(nIndexNotes + 1) + L".xml";
        std::wstring strFileSlidePath = m_strDestPath + FILE_SEPARATOR_STR + L"ppt" + FILE_SEPARATOR_STR + L"notesSlides" + FILE_SEPARATOR_STR;

        NSFile::CFileBinary oFile;
        oFile.CreateFileW(strFileSlidePath + strFile);
        oFile.WriteStringUTF8(strXml);
        oFile.CloseFile();

        strFile = L"notesSlide" + std::to_wstring(nIndexNotes + 1) + L".xml.rels";
        oRels.SaveRels(strFileSlidePath + L"_rels" + FILE_SEPARATOR_STR + strFile);
    }

    void CPPTXWriter::WriteSlides()
    {
        m_oManager.WriteAudioCollection(m_pUserInfo->m_oExMedia.m_arAudioCollection);
        for (size_t nIndexS = 0; nIndexS < m_pDocument->m_arSlides.size(); ++nIndexS)
        {
            WriteSlide((int)nIndexS);
        }
    }
    void CPPTXWriter::WriteNotes()
    {
        for (size_t nIndexS = 0; nIndexS < m_pDocument->m_arNotes.size(); ++nIndexS)
        {
            WriteNotes((int)nIndexS);
        }
    }

    void CPPTXWriter::WriteTiming(CStringWriter& oWriter, CRelsGenerator& oRels, int nIndexSlide)
    {
        auto slide_iter = m_pUserInfo->m_mapSlides.find(m_pUserInfo->m_arrSlidesOrder[nIndexSlide]);
        CSlide* pCSlide = m_pDocument->m_arSlides[nIndexSlide];

        auto intermediateSlideAnimation = Intermediate::ParseSlideAnimation(slide_iter->second, pCSlide);
        auto timing =
            Converter::Timing(intermediateSlideAnimation).
            Convert(&(m_pUserInfo->m_oExMedia), &oRels);
        const std::wstring strTiming = timing.tnLst.IsInit() || timing.bldLst.IsInit() ? timing.toXML() : L"";
        const std::wstring strModern = std::wstring::npos == strTiming.find(L"<p:seq") ? GetModernTiming(slide_iter->second, oRels, oWriter.GetData()) : L"";
        oWriter.WriteString(strModern.empty() ? strTiming : strModern);
    }
    // Animations that old programs don't know, like the ones of the parts of a diagram, are stored next to the old records.
    // They are only used for slides without old animations: these may have been added later by an old program
    std::wstring CPPTXWriter::GetModernTiming(CRecordSlide* pSlide, CRelsGenerator& oRels, const std::wstring& strSlide)
    {
        std::vector<RoundTripAnimationAtom12Atom*> arTimings;
        pSlide->GetRecordsByType(&arTimings, true, true);
        RoundTripPart oPart;
        if (arTimings.empty() || !oPart.Load(arTimings[0], m_pUserInfo->m_pDocumentInfo->m_pCommonInfo->tempPath, {L"drs", L"timingInfo.xml"}))
            return L"";

        const std::map<std::wstring, std::wstring> mapIds = GetModernShapeIds(pSlide);
        std::wstring strResult = oPart.GetXml([&oRels](const std::wstring& image) { return oRels.WriteImage(image); });
        const std::wstring strAttribute = L" spid=\"";
        const bool bParts = std::wstring::npos != strResult.find(L"<p:graphicEl>");
        for (size_t nPos = strResult.find(strAttribute); std::wstring::npos != nPos; nPos = strResult.find(strAttribute, nPos))
        {
            nPos += strAttribute.length();
            const size_t nEnd = strResult.find(L'"', nPos);
            const auto oFound = mapIds.find(strResult.substr(nPos, nEnd - nPos));
            if (mapIds.end() == oFound)
                return L"";
            // The parts of a diagram that was written as a picture don't exist
            const std::wstring strId = L"<p:cNvPr id=\"" + oFound->second + L"\"";
            if (std::wstring::npos == strSlide.find((bParts ? L"<p:nvGraphicFramePr>" : L"") + strId))
                return L"";
            strResult.replace(nPos, nEnd - nPos, oFound->second);
        }
        return strResult;
    }
    // Id in newer programs -> id in the old file
    std::map<std::wstring, std::wstring> CPPTXWriter::GetModernShapeIds(CRecordSlide* pSlide)
    {
        std::map<std::wstring, std::wstring> mapIds;
        std::vector<CRecordShapeContainer*> arShapes;
        pSlide->GetRecordsByType(&arShapes, true);
        for (CRecordShapeContainer* pContainer : arShapes)
        {
            std::vector<CRecordShape*> arShape;
            std::vector<CRecordShapeProperties*> arProperties;
            pContainer->GetRecordsByType(&arShape, false);
            pContainer->GetRecordsByType(&arProperties, false);
            for (CRecordShapeProperties* pProperties : arProperties)
            {
                for (const CProperty& oProperty : pProperties->m_oProperties.m_arProperties)
                {
                    if (ODRAW::metroBlob != oProperty.m_ePID || !oProperty.m_pOptions || oProperty.m_lValue <= 0 || arShape.empty())
                        continue;
                    COfficeUtils oUtils(nullptr);
                    BYTE* pData = nullptr;
                    ULONG nSize = 0;
                    XmlUtils::CXmlNode oNode;
                    if (S_OK == oUtils.LoadFileFromArchive(oProperty.m_pOptions, oProperty.m_lValue, L"drs/downrev.xml", &pData, nSize) && pData &&
                        oNode.FromXmlStringA(std::string((const char*)pData, nSize)))
                    {
                        const std::wstring strId = oNode.GetAttribute(L"shapeId");
                        if (!strId.empty() && L"0" != strId)
                            mapIds[strId] = std::to_wstring(arShape[0]->m_nID);
                    }
                    delete[] pData;
                }
            }
        }
        return mapIds;
    }
}
