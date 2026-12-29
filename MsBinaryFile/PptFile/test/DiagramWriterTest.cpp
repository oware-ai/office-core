// SPDX-FileCopyrightText: 2026 Euro-Office contributors
// SPDX-License-Identifier: AGPL-3.0-only

// A diagram (SmartArt) in an old presentation: a picture, and a package with the diagram in its properties

#include "gtest/gtest.h"

#include "../PPTXWriter/DiagramWriter.h"
#include "../PPTXWriter/ImageManager.h"
#include "../../../DesktopEditor/common/Directory.h"
#include "../../../DesktopEditor/common/File.h"
#include "../../../OfficeUtils/src/OfficeUtils.h"

using namespace PPT;

namespace
{
    const std::wstring SEP = FILE_SEPARATOR_STR;
    const std::string c_sRelations = "http://schemas.openxmlformats.org/officeDocument/2006/relationships/";

    class DiagramWriter : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            m_sDir = NSDirectory::CreateDirectoryWithUniqueName(NSDirectory::GetTempPath());
            for (const wchar_t* name : {L"package", L"temp", L"ppt"})
                NSDirectory::CreateDirectory(m_sDir + SEP + name);
        }
        void TearDown() override
        {
            NSDirectory::DeleteDirectory(m_sDir);
        }

        void AddFile(const std::wstring& name, const std::string& content)
        {
            const std::wstring path = m_sDir + SEP + L"package" + SEP + name;
            NSDirectory::CreateDirectories(path.substr(0, path.rfind(L'/')));
            NSFile::CFileBinary file;
            ASSERT_TRUE(file.CreateFileW(path));
            file.WriteFile((const BYTE*)content.data(), (DWORD)content.size());
        }
        std::string GetFile(const std::wstring& name)
        {
            std::string content;
            NSFile::CFileBinary::ReadAllTextUtf8A(m_sDir + SEP + L"ppt" + SEP + name, content);
            return content;
        }
        // imageTarget: what the relation of the data names
        std::vector<BYTE> GetPackage(const std::string& imageTarget = "../media/image1.png")
        {
            const std::string xml = "<?xml version=\"1.0\"?>", rels = "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">";
            const auto part = [&](const std::string& id, const std::string& type, const std::string& target)
            {
                return "<Relationship Id=\"" + id + "\" Type=\"" + type + "\" Target=\"" + target + "\"/>";
            };
            AddFile(L"drs/e2oDoc.xml", xml + "<p:E2oFrame xmlns:p=\"p\"><p:nvGraphicFramePr><p:cNvPr id=\"77\" name=\"R&amp;D\" descr=\"Plan\"/><p:cNvGraphicFramePr/><p:nvPr/></p:nvGraphicFramePr>"
                "<p:xfrm xmlns:a=\"a\"><a:off x=\"1524000\" y=\"1397001\"/><a:ext cx=\"6096000\" cy=\"4064000\"/></p:xfrm><a:graphic xmlns:a=\"a\"><a:graphicData uri=\"d\">"
                "<dgm:relIds xmlns:dgm=\"d\" xmlns:r=\"r\" r:dm=\"rId1\" r:lo=\"rId2\" r:qs=\"rId3\" r:cs=\"rId4\"/></a:graphicData></a:graphic></p:E2oFrame>");
            AddFile(L"drs/downrev.xml", xml + "<a:downRevStg xmlns:a=\"a\" shapeId=\"77\"><a:preciseEffectOffsets><a:l n=\"0\" d=\"6096000\"/><a:t n=\"-50800\" d=\"4064000\"/>"
                "<a:r n=\"0\" d=\"6096000\"/><a:b n=\"165100\" d=\"4064000\"/></a:preciseEffectOffsets></a:downRevStg>");
            AddFile(L"drs/_rels/e2oDoc.xml.rels", xml + rels + part("rId1", c_sRelations + "diagramData", "diagrams/data1.xml") + part("rId2", c_sRelations + "diagramLayout", "diagrams/layout1.xml") +
                part("rId3", c_sRelations + "diagramQuickStyle", "diagrams/quickStyle1.xml") + part("rId4", c_sRelations + "diagramColors", "diagrams/colors1.xml") +
                part("rId5", "http://schemas.microsoft.com/office/2007/relationships/diagramDrawing", "diagrams/drawing1.xml") + "</Relationships>");
            AddFile(L"drs/diagrams/data1.xml", "<dgm:dataModel xmlns:dgm=\"d\" xmlns:dsp=\"s\"><dsp:dataModelExt relId=\"rId5\" minVer=\"1\"/></dgm:dataModel>");
            for (const wchar_t* name : {L"layout1", L"quickStyle1", L"colors1", L"drawing1"})
                AddFile(std::wstring(L"drs/diagrams/") + name + L".xml", "<a/>");
            AddFile(L"drs/diagrams/_rels/data1.xml.rels", xml + rels + part("rId9", c_sRelations + "image", imageTarget) + "</Relationships>");
            AddFile(L"drs/media/image1.png", "image");

            const std::wstring zip = m_sDir + SEP + L"package.zip";
            COfficeUtils utils(nullptr);
            EXPECT_EQ(S_OK, utils.CompressFileOrDirectory(m_sDir + SEP + L"package", zip));
            BYTE* data = nullptr;
            DWORD size = 0;
            EXPECT_TRUE(NSFile::CFileBinary::ReadAllBytes(zip, &data, size));
            std::vector<BYTE> result(data, data + size);
            delete[] data;
            return result;
        }
        std::wstring m_sDir;
    };
}

TEST_F(DiagramWriter, PartsAreWritten)
{
    CDiagramWriter diagram;
    ASSERT_TRUE(diagram.Load(GetPackage()));
    EXPECT_EQ(L"R&D", diagram.GetAttribute(L"name"));
    EXPECT_EQ(L"Plan", diagram.GetAttribute(L"descr"));

    CMediaManager media;
    media.SetDstMedia(m_sDir + SEP + L"ppt" + SEP + L"media" + SEP);
    media.SetDstDiagrams(m_sDir + SEP + L"ppt" + SEP + L"diagrams" + SEP);
    media.SetTempMedia(m_sDir + SEP + L"temp");
    NSDirectory::CreateDirectory(m_sDir + SEP + L"ppt" + SEP + L"media");
    CRelsGenerator rels(&media);
    const std::wstring graphic = diagram.Write(media, rels);
    EXPECT_NE(std::wstring::npos, graphic.find(L"r:dm=\"rId1\" r:lo=\"rId2\" r:qs=\"rId3\" r:cs=\"rId4\""));

    EXPECT_NE(std::string::npos, GetFile(L"diagrams" + SEP + L"data1.xml").find("relId=\"rId5\"")) << "The drawing is the fifth relation here too";
    EXPECT_EQ("<a/>", GetFile(L"diagrams" + SEP + L"drawing1.xml"));
    const std::string relations = GetFile(L"diagrams" + SEP + L"_rels" + SEP + L"data1.xml.rels");
    EXPECT_NE(std::string::npos, relations.find("Id=\"rId9\"")) << relations;
    EXPECT_NE(std::string::npos, relations.find("Target=\"../media/image1.png\"")) << relations;
    EXPECT_EQ("image", GetFile(L"media" + SEP + L"image1.png"));
    EXPECT_NE(std::wstring::npos, media.GetDiagramTypes().find(L"/ppt/diagrams/colors1.xml"));

    // The next one has other names
    const std::wstring next = diagram.Write(media, rels);
    EXPECT_NE(graphic, next);
    EXPECT_NE(std::string::npos, GetFile(L"diagrams" + SEP + L"data2.xml").find("relId=\"rId10\""));
}

TEST_F(DiagramWriter, PositionOfTheDiagram)
{
    CDiagramWriter diagram;
    ASSERT_TRUE(diagram.Load(GetPackage()));

    CDiagramWriter::Rect picture;
    picture.x = 1524000;
    picture.y = 1346200;
    picture.cx = 6096000;
    picture.cy = 4279900;
    CDiagramWriter::Rect position = diagram.GetPosition(picture);
    EXPECT_DOUBLE_EQ(1397001, position.y) << "Not rounded to the units of old presentations";
    EXPECT_DOUBLE_EQ(4064000, position.cy);

    // Moved and half as large in an old program
    picture.x = 0;
    picture.y = 0;
    picture.cx /= 2;
    picture.cy /= 2;
    position = diagram.GetPosition(picture);
    EXPECT_DOUBLE_EQ(0, position.x);
    EXPECT_NEAR(25400, position.y, 1);
    EXPECT_NEAR(3048000, position.cx, 1);
    EXPECT_NEAR(2032000, position.cy, 1);
}

TEST_F(DiagramWriter, OthersStayPictures)
{
    CDiagramWriter diagram;
    EXPECT_FALSE(diagram.Load({}));
    EXPECT_FALSE(diagram.Load({'P', 'K', 3, 4, 0}));
    EXPECT_FALSE(diagram.Load(GetPackage("../media/missing.png")));
    EXPECT_FALSE(diagram.Load(GetPackage("../../../image1.png")));
}
