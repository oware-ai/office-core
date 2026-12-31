/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Valid content that hardly any file has survives the editor's format. Fixtures: ExampleFiles/rare_content.py.

#include "common.h"

#include <gtest/gtest.h>

#include <ctime>
#include <string>
#include <vector>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	// folder: of the saved file
	void Save(const std::wstring& extension, std::wstring& folder)
	{
		std::string error;
		const std::wstring work  = GetWorkDir();
		const std::wstring bin   = work + SEP + L"Editor.bin";
		const std::wstring saved = work + SEP + L"rare." + extension;
		folder = work + SEP + L"rare_" + extension + SEP;
		ASSERT_TRUE(ConvertTo(L"ExampleFiles" + SEP + extension + L"2bin" + SEP + L"rare_content." + extension, bin, work, error)) << error;
		ASSERT_TRUE(ConvertTo(bin, saved, work, error)) << error;
		ASSERT_TRUE(Unpack(saved, folder, error)) << error;
	}
	void ExpectAll(const std::string& xml, const std::vector<std::string>& texts)
	{
		for (const std::string& text : texts)
			EXPECT_EQ(Count(xml, text), 1u) << text << "\n" << xml;
	}
}

TEST(RareContent, OfAWorkbook)
{
	std::wstring folder;
	ASSERT_NO_FATAL_FAILURE(Save(L"xlsx", folder));

	const std::string workbook = ReadFileBytes(folder + L"xl" + SEP + L"workbook.xml");
	ExpectAll(workbook, {"revisionsPassword=\"CBEA\"", "lockRevision=\"1\"", "workbookPassword=\"CBEB\"", "<smartTagPr ", "<smartTagType ", "<fileRecoveryPr "});
	EXPECT_LT(workbook.find("<smartTagPr "), workbook.find("<smartTagTypes"));
	EXPECT_LT(workbook.find("<smartTagTypes"), workbook.find("<fileRecoveryPr "));

	const std::string sheet = ReadFileBytes(folder + L"xl" + SEP + L"worksheets" + SEP + L"sheet1.xml");
	ExpectAll(sheet, {"calendarType=\"hijri\"", "<cellSmartTags r=\"A2\"", "key=\"k\""});
	EXPECT_LT(sheet.find("<pageMargins "), sheet.find("<smartTags"));

	ExpectAll(ReadFileBytes(folder + L"xl" + SEP + L"connections.xml"),
		{"credentials=\"stored\"", "singleSignOnId=\"x\"", "<parameter ", "cell=\"One!$A$1\"", "parsePre=\"1\"", "?a=1&amp;b=2", "<s v=\"t\"", "<x v=\"2\"",
		 "delimiter=\"|\"", "type=\"DMY\"", "id=\"1\"", "id=\"2\"", "id=\"3\""});
}

TEST(RareContent, OfADocument)
{
	std::wstring folder;
	ASSERT_NO_FATAL_FAILURE(Save(L"docx", folder));

	const std::string xml = ReadFileBytes(folder + L"word" + SEP + L"document.xml");
	ExpectAll(xml, {"w:code=\"9\"", "w:code=\"13\"", "<w:oMath", "DATE \\@ &quot;yyyy&quot;", "DATE \\@ &quot;dd&quot;"});
	EXPECT_NE(xml.find("normalEastAsianFlow=\"1\""), std::string::npos) << xml;
	EXPECT_NE(xml.find("<a:srgbClr val=\"0000FF\""), std::string::npos) << xml;

	ExpectAll(ReadFileBytes(folder + L"word" + SEP + L"settings.xml"), {"<w:writeProtection w:recommended=\"1\"", "<w:revisionView w:markup=\"0\""});

	char year[16] = {};
	const time_t now = time(nullptr);
	strftime(year, sizeof(year), ">%Y<", localtime(&now));
	EXPECT_NE(xml.find(year), std::string::npos) << xml;
}

TEST(RareContent, OfAPresentation)
{
	std::wstring folder;
	ASSERT_NO_FATAL_FAILURE(Save(L"pptx", folder));

	const std::string xml = ReadFileBytes(folder + L"ppt" + SEP + L"slides" + SEP + L"slide1.xml");
	ExpectAll(xml, {"<a:srgbClr val=\"FF8000\"><a:alpha val=\"40000\"", "<a:custDash><a:ds d=\"100000\" sp=\"200000\"/><a:ds d=\"700000\" sp=\"300000\"/></a:custDash>",
		"<a:uLn w=\"25400\"", "<a:uLnTx/>", "flip=\"xy\"", "<a:tileRect r=\"-50000\"", "<a:lightRig rig=\"threePt\"", "extrusionH=\"57150\""});
	// Of the shape and of its text
	EXPECT_EQ(Count(xml, "action=\"ppaction://hlinkshowjump?jump=endshow\""), 2u) << xml;
	EXPECT_EQ(Count(xml, "name=\"click.wav\""), 2u) << xml;

	ExpectAll(xml, {"rtl=\"1\"", "anchorCtr=\"1\"", "horzOverflow=\"overflow\"", "vert=\"wordArtVert\"", "anchor=\"just\"", "vert=\"mongolianVert\"", "anchor=\"dist\"",
		"<a:prstDash val=\"sysDashDotDot\"", "cmpd=\"dbl\"", "<a:lnTlToBr", "<a:lnBlToTr", "prstMaterial=\"metal\""});
	// The order of the schema
	EXPECT_LT(xml.find("0A0B0C"), xml.find("<a:tableStyleId>"));
	EXPECT_LT(xml.find("<a:cell3D"), xml.find("0D0E0F"));

	const std::string styles = ReadFileBytes(folder + L"ppt" + SEP + L"tableStyles.xml");
	ExpectAll(styles, {"styleName=\"A &amp; &lt;B&gt;\"", "<a:effect><a:effectLst>", "b=\"on\"", "<a:font><a:latin typeface=\"Georgia\"", "<a:tl2br>", "<a:bevel"});

	const std::string properties = ReadFileBytes(folder + L"ppt" + SEP + L"presProps.xml");
	ExpectAll(properties, {"<p:htmlPubPr r:id=\"rId1\"", " showSpeakerNotes=\"0\" title=\"A &amp; B\"", "<p:sldRg st=\"1\" end=\"1\"", "<p:browse showScrollbar=\"0\""});
	ExpectAll(ReadFileBytes(folder + L"ppt" + SEP + L"_rels" + SEP + L"presProps.xml.rels"), {"Id=\"rId1\"", "/htmlPubSaveAs\"", "Target=\"http://www.example.com/deck.htm?a=1&amp;b=2\" TargetMode=\"External\""});
}
