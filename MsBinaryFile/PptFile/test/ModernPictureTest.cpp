// SPDX-FileCopyrightText: 2026 Euro-Office contributors
// SPDX-License-Identifier: AGPL-3.0-only

// Text and effects that old presentations can't hold: a picture of the shape, and the shape itself in its properties

#include "gtest/gtest.h"

#include "../PPTXWriter/ImageManager.h"
#include "../PPTXWriter/ModernPicture.h"
#include "../PPTXWriter/ShapeWriter.h"
#include "../../../DesktopEditor/common/Directory.h"
#include "../../../DesktopEditor/common/File.h"
#include "../../../OfficeUtils/src/OfficeUtils.h"

using namespace PPT;

namespace
{
    const std::wstring SEP = FILE_SEPARATOR_STR;
    const std::string c_sRelations = "http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
    const std::string c_sText = "<p:txBody><a:bodyPr numCol=\"2\"/><a:p><a:r><a:rPr strike=\"sngStrike\"/><a:t>old</a:t></a:r></a:p></p:txBody>";

    class ModernPicture : public ::testing::Test
    {
    protected:
        void SetUp() override
        {
            m_sDir = NSDirectory::CreateDirectoryWithUniqueName(NSDirectory::GetTempPath());
            for (const wchar_t* name : {L"temp", L"media"})
                NSDirectory::CreateDirectory(m_sDir + SEP + name);
            m_media.SetDstMedia(m_sDir + SEP + L"media" + SEP);
            m_media.SetTempMedia(m_sDir + SEP + L"temp");
            m_media.SetSlides(3);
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
        void AddRelation(const std::string& type, const std::string& target, const std::string& mode = "", const std::wstring& name = L"shapexml.xml")
        {
            AddFile(L"drs/_rels/" + name + L".rels", "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship Id=\"rId1\" Type=\"" +
                c_sRelations + type + "\" Target=\"" + target + "\"" + mode + "/></Relationships>");
        }
        // The picture is 1/10 larger at each side
        void AddOffsets()
        {
            AddFile(L"drs/downrev.xml", "<a:downRevStg xmlns:a=\"a\"><a:preciseEffectOffsets><a:l n=\"-100000\" d=\"1000000\"/><a:t n=\"-50000\" d=\"500000\"/>"
                "<a:r n=\"100000\" d=\"1000000\"/><a:b n=\"50000\" d=\"500000\"/></a:preciseEffectOffsets></a:downRevStg>");
        }
        std::string GetShape(const std::string& text = c_sText, const std::string& transform = "", const std::string& look = "<a:noFill/>")
        {
            return "<p:sp xmlns:p=\"p\" xmlns:a=\"a\" xmlns:r=\"r\"><p:nvSpPr><p:cNvPr id=\"7\" name=\"R&amp;D\" descr=\"Plan\"/><p:cNvSpPr txBox=\"1\"/><p:nvPr><p:ph type=\"title\" idx=\"4294967295\"/></p:nvPr></p:nvSpPr>"
                "<p:spPr><a:xfrm" + transform + "><a:off x=\"300001\" y=\"400001\"/><a:ext cx=\"1000000\" cy=\"500000\"/></a:xfrm><a:prstGeom prst=\"rect\"/>" + look + "</p:spPr>" + text + "</p:sp>";
        }
        std::vector<BYTE> GetPackage()
        {
            const std::wstring zip = m_sDir + SEP + L"package.zip";
            NSFile::CFileBinary::Remove(zip);
            COfficeUtils utils(nullptr);
            EXPECT_EQ(S_OK, utils.CompressFileOrDirectory(m_sDir + SEP + L"package", zip));
            BYTE* data = nullptr;
            DWORD size = 0;
            EXPECT_TRUE(NSFile::CFileBinary::ReadAllBytes(zip, &data, size));
            std::vector<BYTE> result(data, data + size);
            delete[] data;
            return result;
        }
        std::vector<BYTE> GetShapePackage(const std::string& shape)
        {
            AddOffsets();
            AddFile(L"drs/shapexml.xml", shape);
            return GetPackage();
        }
        static ModernPackage::CPosition::Rect GetRect(double x, double y, double cx, double cy)
        {
            ModernPackage::CPosition::Rect result;
            result.x = x;
            result.y = y;
            result.cx = cx;
            result.cy = cy;
            return result;
        }
        std::wstring Write(CModernPicture& shape, const std::wstring& placeholder = L"", bool hasPosition = true)
        {
            CModernPicture::Properties properties;
            properties.id = 14346;
            properties.placeholder = placeholder;
            properties.hasPosition = hasPosition;
            EXPECT_TRUE(shape.GetPosition(m_picture, properties.position));
            return shape.Write(m_media, m_rels, properties);
        }
        static bool Has(const std::wstring& text, const std::wstring& part) { return std::wstring::npos != text.find(part); }

        const ModernPackage::CPosition::Rect m_picture = GetRect(200000, 350000, 1200000, 600000);
        std::wstring m_sDir;
        CMediaManager m_media;
        CRelsGenerator m_rels{&m_media};
    };
}

TEST_F(ModernPicture, ShapeWithItsText)
{
    CModernPicture shape;
    ASSERT_TRUE(shape.Load(GetShapePackage(GetShape())));
    const std::wstring xml = Write(shape);
    EXPECT_TRUE(Has(xml, L"<p:cNvPr id=\"14346\" name=\"R&amp;D\" descr=\"Plan\">")) << "Animations name the id of the picture";
    EXPECT_TRUE(Has(xml, L"txBox=\"1\"")) << xml;
    EXPECT_TRUE(Has(xml, L"strike=\"sngStrike\"")) << xml;
    EXPECT_TRUE(Has(xml, L"numCol=\"2\"")) << xml;
    EXPECT_TRUE(Has(xml, L"x=\"300001\" y=\"400001\"")) << "Not rounded to the units of old presentations: " << xml;
    EXPECT_FALSE(Has(xml, L"4294967295")) << "The placeholder is the one of the picture";
    EXPECT_EQ(0u, xml.find(L"<p:sp>"));
}

TEST_F(ModernPicture, MovedAndResized)
{
    CModernPicture shape;
    ASSERT_TRUE(shape.Load(GetShapePackage(GetShape())));
    ModernPackage::CPosition::Rect position;
    ASSERT_TRUE(shape.GetPosition(GetRect(0, 0, 2400000, 600000), position));
    EXPECT_NEAR(200000, position.x, 1);
    EXPECT_NEAR(50000, position.y, 1);
    EXPECT_NEAR(2000000, position.cx, 1);
    EXPECT_NEAR(500000, position.cy, 1);

    // A turned shape can be moved, but its sides are not those of the picture
    ASSERT_TRUE(shape.Load(GetShapePackage(GetShape(c_sText, " rot=\"1800000\""))));
    EXPECT_FALSE(shape.IsUpright());
    EXPECT_TRUE(shape.GetPosition(GetRect(0, 0, 1200000, 600000), position));
    EXPECT_FALSE(shape.GetPosition(GetRect(0, 0, 2400000, 600000), position));
}

TEST_F(ModernPicture, ChangedAsPicture)
{
    CImageElement element;
    EXPECT_FALSE(CShapeWriter::IsChangedPicture(&element));
    element.m_lcropFromLeft = 100;
    EXPECT_TRUE(CShapeWriter::IsChangedPicture(&element));
    element.m_lcropFromLeft = 0;
    element.m_lpictureBrightness = 5000;
    EXPECT_TRUE(CShapeWriter::IsChangedPicture(&element));
    element.m_lpictureBrightness = 0;
    element.m_dRotate = 90;
    EXPECT_TRUE(CShapeWriter::IsChangedPicture(&element));
}

TEST_F(ModernPicture, PlaceholderKeepsItsLayout)
{
    const std::string flat = "<a:noFill/><a:effectLst/><a:scene3d><a:camera prst=\"orthographicFront\"/></a:scene3d><a:sp3d prstMaterial=\"plastic\"/>";
    CModernPicture shape;
    ASSERT_TRUE(shape.Load(GetShapePackage(GetShape(c_sText, "", flat))));
    std::wstring xml = Write(shape, L"<p:ph type=\"title\"/>", false);
    EXPECT_TRUE(Has(xml, L"<p:nvPr><p:ph type=\"title\"/></p:nvPr>")) << xml;
    for (const wchar_t* name : {L"a:xfrm", L"a:prstGeom", L"a:effectLst", L"a:scene3d", L"a:sp3d"})
        EXPECT_FALSE(Has(xml, name)) << xml;
    EXPECT_TRUE(Has(xml, L"strike=\"sngStrike\"")) << xml;
    EXPECT_TRUE(Has(Write(shape, L"<p:ph type=\"title\"/>"), L"x=\"300001\""));

    ASSERT_TRUE(shape.Load(GetShapePackage(GetShape(c_sText, "", "<a:sp3d><a:bevelT/></a:sp3d>"))));
    EXPECT_TRUE(Has(Write(shape, L"<p:ph type=\"title\"/>"), L"a:bevelT"));
}

TEST_F(ModernPicture, Links)
{
    AddRelation("hyperlink", "https://example.com/", " TargetMode=\"External\"");
    const auto run = [](const std::string& link) {return "<a:r><a:rPr><a:hlinkClick " + link + "/></a:rPr></a:r>";};
    CModernPicture shape;
    ASSERT_TRUE(shape.Load(GetShapePackage(GetShape("<p:txBody>" + run("r:id=\"rId1\"") + run("r:id=\"\" action=\"ppaction://hlinksldjump?num=2\"") +
        run("r:id=\"\" action=\"ppaction://hlinksldjump?num=4\"") + run("r:id=\"\" action=\"ppaction://hlinkshowjump?jump=nextslide\"") + "</p:txBody>"))));
    m_rels.WriteHyperlink(L"https://example.org/", true);
    const std::wstring xml = Write(shape);
    EXPECT_TRUE(Has(xml, L"r:id=\"rId2\"")) << xml;
    EXPECT_TRUE(Has(xml, L"action=\"ppaction://hlinksldjump\" r:id=\"rId3\"")) << xml;
    EXPECT_FALSE(Has(xml, L"num=")) << "There is no fourth slide: " << xml;
    EXPECT_TRUE(Has(xml, L"action=\"ppaction://hlinkshowjump?jump=nextslide\" r:id=\"\"")) << xml;
}

TEST_F(ModernPicture, PictureWithEffects)
{
    AddOffsets();
    AddFile(L"drs/media/image1.png", "image");
    AddRelation("image", "media/image1.png", "", L"picturexml.xml");
    AddFile(L"drs/picturexml.xml", "<p:pic xmlns:p=\"p\" xmlns:a=\"a\" xmlns:r=\"r\"><p:nvPicPr><p:cNvPr id=\"7\" name=\"Soft\"/><p:cNvPicPr/><p:nvPr/></p:nvPicPr><p:blipFill><a:blip r:embed=\"rId1\"/></p:blipFill>"
        "<p:spPr><a:xfrm><a:off x=\"300001\" y=\"400001\"/><a:ext cx=\"1000000\" cy=\"500000\"/></a:xfrm><a:effectLst><a:softEdge rad=\"63500\"/></a:effectLst></p:spPr></p:pic>");
    m_rels.WriteHyperlink(L"https://example.org/", true);
    CModernPicture picture;
    ASSERT_TRUE(picture.Load(GetPackage()));
    const std::wstring xml = Write(picture);
    EXPECT_EQ(0u, xml.find(L"<p:pic>"));
    EXPECT_TRUE(Has(xml, L"r:embed=\"rId2\"")) << xml;
    EXPECT_TRUE(Has(xml, L"a:softEdge")) << xml;
    std::string image;
    EXPECT_TRUE(NSFile::CFileBinary::ReadAllTextUtf8A(m_sDir + SEP + L"media" + SEP + L"image1.png", image));
    EXPECT_EQ("image", image);
}

TEST_F(ModernPicture, OthersStayPictures)
{
    CModernPicture shape;
    EXPECT_FALSE(shape.Load({}));
    EXPECT_FALSE(shape.Load({'P', 'K', 3, 4, 0}));
    AddFile(L"drs/shapexml.xml", GetShape());
    EXPECT_FALSE(shape.Load(GetPackage())) << "Nothing says that the picture shows the shape";
    AddRelation("image", "media/missing.png");
    EXPECT_FALSE(shape.Load(GetShapePackage(GetShape())));
    AddRelation("image", "../../image1.png");
    EXPECT_FALSE(shape.Load(GetShapePackage(GetShape())));
    AddRelation("oleObject", "embeddings/object1.bin");
    EXPECT_FALSE(shape.Load(GetShapePackage(GetShape())));
}
