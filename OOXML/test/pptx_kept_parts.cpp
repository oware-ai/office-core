/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Parts of a presentation that the editor doesn't use have to get into Editor.bin and out of it again.
// Fixture: ExampleFiles/pptx2bin/kept_parts.py.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	class PptxKeptParts : public ::testing::Test
	{
	protected:
		void SetUp() override
		{
			const std::wstring source = L"ExampleFiles" FILE_SEPARATOR_STR L"pptx2bin" FILE_SEPARATOR_STR L"kept_parts.pptx";
			const std::wstring bin    = GetWorkDir() + FILE_SEPARATOR_STR L"Editor.bin";
			const std::wstring pptx   = GetWorkDir() + FILE_SEPARATOR_STR L"result.pptx";
			dir = GetWorkDir() + FILE_SEPARATOR_STR L"result";

			std::string error;
			ASSERT_TRUE(ConvertTo(source, bin, GetWorkDir(), error)) << error;
			ASSERT_TRUE(ConvertTo(bin, pptx, GetWorkDir(), error)) << error;
			ASSERT_TRUE(Unpack(pptx, dir, error)) << error;
		}
		std::string Part(const std::wstring& path) const
		{
			return ReadFileBytes(dir + FILE_SEPARATOR_STR L"ppt" FILE_SEPARATOR_STR + path);
		}
		static bool Has(const std::string& xml, const std::string& text)
		{
			return std::string::npos != xml.find(text);
		}

		std::wstring dir;
	};
}

TEST_F(PptxKeptParts, CustomShowsPointToTheirSlides)
{
	const std::string xml  = Part(L"presentation.xml");
	const std::string rels = Part(L"_rels" FILE_SEPARATOR_STR L"presentation.xml.rels");
	const size_t first  = xml.find("<p:custShow name=\"Short &amp; sweet\" id=\"0\">");
	const size_t second = xml.find("<p:custShow name=\"Two\" id=\"3\">");
	ASSERT_NE(first, std::string::npos) << xml;
	ASSERT_NE(second, std::string::npos) << xml;

	const size_t slide = xml.find("<p:sld ", first);
	EXPECT_EQ(RelTarget(rels, XmlAttribute(xml, "r:id", slide)), "slides/slide2.xml");
	EXPECT_EQ(RelTarget(rels, XmlAttribute(xml, "r:id", xml.find("<p:sld ", slide + 1))), "slides/slide1.xml");
	EXPECT_EQ(RelTarget(rels, XmlAttribute(xml, "r:id", xml.find("<p:sld ", second))), "slides/slide1.xml");
}

TEST_F(PptxKeptParts, SectionsPointToTheirSlides)
{
	const std::string xml = Part(L"presentation.xml");
	const size_t intro = xml.find("name=\"Intro\"");
	const size_t rest  = xml.find("name=\"Rest &amp; end\"");
	ASSERT_NE(std::string::npos, intro);
	ASSERT_NE(std::string::npos, rest);
	EXPECT_LT(intro, xml.find("p14:sldId id=\"256\""));
	EXPECT_LT(rest, xml.find("p14:sldId id=\"257\"")) << "The slide had id 999, slides are numbered again on saving";
}

TEST_F(PptxKeptParts, SettingsKeepTheirXmlAndNamespaces)
{
	const std::string presentation = Part(L"presentation.xml");
	EXPECT_TRUE(Has(presentation, "<p:photoAlbum bw=\"1\"")) << presentation;
	EXPECT_TRUE(Has(presentation, "<p:kinsoku lang=\"ja-JP\"")) << presentation;
	EXPECT_TRUE(Has(presentation, "<p:modifyVerifier ")) << presentation;
	EXPECT_TRUE(Has(presentation, "<p15:sldGuideLst")) << presentation;
	// Declared at the root of the source
	EXPECT_TRUE(Has(presentation, "xmlns:p15=\"http://schemas.microsoft.com/office/powerpoint/2012/main\"")) << presentation;

	const std::string properties = Part(L"presProps.xml");
	EXPECT_TRUE(Has(properties, "<p:prnPr prnWhat=\"handouts3\"")) << properties;
	EXPECT_TRUE(Has(properties, "<p14:laserClr>")) << properties;
	EXPECT_TRUE(Has(properties, "<p:clrMru><a:srgbClr val=\"CCFFCC\"/>")) << properties;
	EXPECT_TRUE(Has(properties, "<p14:defaultImageDpi val=\"32767\"/>")) << properties;
	EXPECT_LT(properties.find("<p:prnPr"), properties.find("<p:showPr"));
	EXPECT_LT(properties.find("</p:showPr>"), properties.find("<p:clrMru>"));
}

TEST_F(PptxKeptParts, MastersAreWritten)
{
	const std::string master = Part(L"slideMasters" FILE_SEPARATOR_STR L"slideMaster1.xml");
	EXPECT_TRUE(Has(master, "<p:fade")) << "transition of the master";
	EXPECT_TRUE(Has(master, "presetClass=\"entr\"")) << "animation of the master";
	EXPECT_LT(master.find("</p:sldLayoutIdLst>"), master.find("<p:transition"));
	EXPECT_TRUE(Has(master, "pos=\"777\"")) << "guide of the master";

	const std::string layout = Part(L"slideLayouts" FILE_SEPARATOR_STR L"slideLayout2.xml");
	EXPECT_TRUE(Has(layout, "presetClass=\"entr\"")) << "animation of the layout";
	EXPECT_TRUE(Has(layout, "pos=\"888\"")) << "guide of the layout";

	EXPECT_TRUE(Has(Part(L"handoutMasters" FILE_SEPARATOR_STR L"handoutMaster1.xml"), "HANDOUT HEADER"));
	// Only the relationship says that there is a notes master
	EXPECT_FALSE(Part(L"notesMasters" FILE_SEPARATOR_STR L"notesMaster1.xml").empty());
	EXPECT_TRUE(Has(Part(L"presentation.xml"), "<p:notesMasterIdLst>"));
}

TEST_F(PptxKeptParts, ThemesKeepTheirFamilyAndOwnColours)
{
	const std::string theme = Part(L"theme" FILE_SEPARATOR_STR L"theme1.xml");
	EXPECT_TRUE(Has(theme, "<a:custClr name=\"Brand\"><a:srgbClr val=\"13579B\"/></a:custClr>")) << theme;
	EXPECT_TRUE(Has(theme, "<thm15:themeFamily ")) << theme;
	// The empty name lets Office choose a font for the language
	EXPECT_TRUE(Has(theme, "<a:ea typeface=\"\"")) << theme;
	EXPECT_TRUE(Has(theme, "<a:cs typeface=\"\"")) << theme;
	EXPECT_LT(theme.find("</a:objectDefaults>"), theme.find("<a:custClrLst>"));
	EXPECT_LT(theme.find("</a:custClrLst>"), theme.find("<a:extLst><a:ext uri=\"{05A4C25C"));
}

TEST_F(PptxKeptParts, ShapesKeepWhatTheEditorDoesNotDraw)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const size_t shape = slide.find("name=\"Cube\"");
	ASSERT_NE(shape, std::string::npos) << slide;
	EXPECT_NE(slide.find("<adec:decorative ", shape), std::string::npos) << slide;
	EXPECT_NE(slide.find("<a:camera prst=\"isometricTopUp\"", shape), std::string::npos) << slide;
	EXPECT_NE(slide.find("extrusionH=\"762000\"", shape), std::string::npos) << slide;
}

TEST_F(PptxKeptParts, TagsStayWithTheirShapeAndSlide)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const std::string rels  = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	ASSERT_EQ(Count(slide, "<p:tags "), 2u) << slide;

	const size_t ofShape = slide.find("<p:tags ");
	const size_t ofSlide = slide.find("<p:tags ", ofShape + 1);
	EXPECT_LT(ofShape, slide.find("</p:spTree>"));
	EXPECT_GT(ofSlide, slide.find("</p:spTree>"));

	const auto getTags = [&](const std::string& xml, const std::string& rels, size_t pos)
	{
		const std::string target = RelTarget(rels, XmlAttribute(xml, "r:id", pos)); // ../tags/tag1.xml
		const size_t slash = target.rfind('/');
		if (std::string::npos == slash)
			return std::string();
		const std::string name = target.substr(slash + 1);
		EXPECT_EQ(Count(ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml"), "PartName=\"/ppt/tags/" + name + "\""), 1u);
		return Part(L"tags" FILE_SEPARATOR_STR + std::wstring(name.begin(), name.end()));
	};
	EXPECT_TRUE(Has(getTags(slide, rels, ofShape), "val=\"of the shape &amp; more\"")) << rels;
	EXPECT_TRUE(Has(getTags(slide, rels, ofSlide), "val=\"of the slide\"")) << rels;

	const std::string presentation = Part(L"presentation.xml");
	const size_t ofAll = presentation.find("<p:tags ");
	ASSERT_NE(ofAll, std::string::npos) << presentation;
	EXPECT_TRUE(Has(presentation, "<p:custDataLst><p:tags ")) << presentation;
	EXPECT_LT(ofAll, presentation.find("<p:kinsoku"));
	EXPECT_TRUE(Has(getTags(presentation, Part(L"_rels" FILE_SEPARATOR_STR L"presentation.xml.rels"), ofAll), "val=\"of the presentation\""));
}

TEST_F(PptxKeptParts, TransitionsKeepTheirEffectAndSound)
{
	const std::string xml  = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const std::string rels = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	EXPECT_EQ(Count(xml, "<p15:prstTrans prst=\"curtains\""), 1u) << xml;
	EXPECT_TRUE(Has(xml, "p14:dur=\"6000\"")) << xml;
	EXPECT_TRUE(Has(xml, "xmlns:p15=\"http://schemas.microsoft.com/office/powerpoint/2012/main\"")) << xml;
	EXPECT_EQ(Count(xml, "<p:snd "), 2u) << xml;

	const std::string target = RelTarget(rels, XmlAttribute(xml, "r:embed", xml.find("<p:snd ")));
	ASSERT_EQ(target.compare(0, 9, "../media/"), 0) << target;
	EXPECT_EQ(Part(L"media" FILE_SEPARATOR_STR + std::wstring(target.begin() + 9, target.end())), "RIFF of the bell");
	EXPECT_TRUE(Has(ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml"), "Extension=\"wav\""));
}

TEST_F(PptxKeptParts, ObjectsStayNextToTheirPicture)
{
	const std::string slide = Part(L"slides" FILE_SEPARATOR_STR L"slide2.xml");
	const std::string rels  = Part(L"slides" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"slide2.xml.rels");
	const std::string types = ReadFileBytes(dir + FILE_SEPARATOR_STR L"[Content_Types].xml");
	ASSERT_EQ(Count(slide, "<mc:Fallback><p:pic>"), 3u) << slide;
	EXPECT_EQ(Count(slide, "<p:pic>"), 3u) << "Each picture is there once";
	// It was declared at the root of the slide
	EXPECT_TRUE(Has(slide, "xmlns:p14=\"http://schemas.microsoft.com/office/powerpoint/2010/main\"")) << slide;

	const auto getFile = [&](const std::string& element, const std::string& attribute, const std::string& type)
	{
		const std::string target = RelTarget(rels, XmlAttribute(slide, attribute, slide.find(element)));
		EXPECT_EQ(target.substr(0, 3), "../") << element << rels;
		const std::string name = target.size() > 3 ? target.substr(3) : "";
		EXPECT_TRUE(Has(types, "PartName=\"/ppt/" + name + "\" ContentType=\"" + type + "\"")) << types;
		std::wstring path;
		for (char c : name)
			path += '/' == c ? std::wstring(FILE_SEPARATOR_STR) : std::wstring(1, c);
		return Part(path);
	};
	EXPECT_EQ(getFile("<am3d:model3d ", "r:embed", "model/gltf.binary"), "glTF of the model");
	EXPECT_TRUE(Has(getFile("<p:contentPart ", "r:id", "application/inkml+xml"), "<inkml:trace>1 2, 3 4</inkml:trace>"));
	const std::string addIn = getFile("<we:webextensionref ", "r:id", "application/vnd.ms-office.webextension+xml");
	EXPECT_TRUE(Has(addIn, "id=\"wa000000000\"")) << addIn;
	EXPECT_FALSE(Has(addIn, "we:snapshot")) << "It points to a part that isn't there";
	EXPECT_TRUE(Has(slide, "<p14:cNvPr id=\"82\" name=\"Ink\"")) << slide;
	EXPECT_TRUE(Has(slide, "<p14:xfrm><a:off x=\"2000000\" y=\"200000\">")) << slide;
}
