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
