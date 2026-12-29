/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Name, exact size and colours of an embedded object. The editor only knows its size in twips.

#include "common.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	// attributes: of p:oleObj, embed: what is in it. Returns the slide that was saved
	std::string Save(const std::string& attributes, const std::string& embed)
	{
		const std::string relations = "http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
		std::wstring withRels, source;
		std::string error;
		const std::wstring slide = L"ppt/slides/slide1.xml";
		// Any data will do for the object
		const bool isPrepared = TransformXlsxPart(L"ExampleFiles" + SEP + L"pptx2bin" + SEP + L"kept_parts.pptx", L"ppt/slides/_rels/slide1.xml.rels", [&](const std::string& xml)
		{
			std::string result = xml;
			return result.insert(result.rfind("</Relationships>"), "<Relationship Id=\"rId90\" Type=\"" + relations + "oleObject\" Target=\"../media/audio1.wav\"/>"
				"<Relationship Id=\"rId91\" Type=\"" + relations + "image\" Target=\"../media/handout.png\"/>");
		}, withRels) && TransformXlsxPart(withRels, slide, [&](const std::string& xml)
		{
			std::string result = xml;
			return result.insert(result.rfind("</p:spTree>"), "<p:graphicFrame><p:nvGraphicFramePr><p:cNvPr id=\"90\" name=\"Object 90\"/><p:cNvGraphicFramePr/><p:nvPr/></p:nvGraphicFramePr>"
				"<p:xfrm><a:off x=\"100000\" y=\"100000\"/><a:ext cx=\"914400\" cy=\"914400\"/></p:xfrm>"
				"<a:graphic><a:graphicData uri=\"http://schemas.openxmlformats.org/presentationml/2006/ole\"><p:oleObj " + attributes + " r:id=\"rId90\" progId=\"Package\">" + embed +
				"<p:pic><p:nvPicPr><p:cNvPr id=\"0\" name=\"\"/><p:cNvPicPr/><p:nvPr/></p:nvPicPr><p:blipFill><a:blip r:embed=\"rId91\"/><a:stretch><a:fillRect/></a:stretch></p:blipFill>"
				"<p:spPr><a:xfrm><a:off x=\"100000\" y=\"100000\"/><a:ext cx=\"914400\" cy=\"914400\"/></a:xfrm><a:prstGeom prst=\"rect\"><a:avLst/></a:prstGeom></p:spPr></p:pic></p:oleObj>"
				"</a:graphicData></a:graphic></p:graphicFrame>");
		}, source);
		const std::wstring dir = GetWorkDir() + SEP;
		if (!isPrepared || !ConvertTo(source, dir + L"Editor.bin", dir, error) || !ConvertTo(dir + L"Editor.bin", dir + L"saved.pptx", GetWorkDir(), error) ||
			!Unpack(dir + L"saved.pptx", dir + L"result", error))
			ADD_FAILURE() << error;
		return ReadFileBytes(dir + L"result" + SEP + L"ppt" + SEP + L"slides" + SEP + L"slide1.xml");
	}
	bool Has(const std::string& xml, const std::string& text)
	{
		return std::string::npos != xml.find(text);
	}
}

TEST(PptxOleProperties, NameSizeAndColoursAreKept)
{
	const std::string xml = Save("name=\"Budget &amp; plan\" showAsIcon=\"1\" imgW=\"914401\" imgH=\"771523\"", "<p:embed followColorScheme=\"full\"/>");
	EXPECT_TRUE(Has(xml, "name=\"Budget &amp; plan\"")) << xml;
	EXPECT_TRUE(Has(xml, "imgW=\"914401\"")) << xml;
	EXPECT_TRUE(Has(xml, "imgH=\"771523\"")) << xml;
	EXPECT_TRUE(Has(xml, "showAsIcon=\"1\"")) << xml;
	EXPECT_TRUE(Has(xml, "<p:embed followColorScheme=\"full\"")) << xml;
	EXPECT_FALSE(Has(xml, "<p:link")) << xml;
}

TEST(PptxOleProperties, NothingIsAdded)
{
	const std::string xml = Save("imgW=\"914400\" imgH=\"771525\"", "<p:embed/>");
	EXPECT_TRUE(Has(xml, "<p:embed")) << xml;
	EXPECT_FALSE(Has(xml, "followColorScheme")) << xml;
	EXPECT_TRUE(Has(xml, "imgW=\"914400\"")) << xml;
}
