/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// What Word keeps beside the text in a file of the old format: settings, theme, web divisions, custom XML, styles and
// lists. ExampleFiles/old_formats/kept_settings.doc and embedded_chart.doc were saved by Word.

#include "common.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <string>

namespace
{
	std::string KeptPart(const std::string& part)
	{
		// one conversion for all tests
		static const std::wstring dir = []
		{
			const std::wstring work = GetWorkDir();
			const std::wstring result = work + FILE_SEPARATOR_STR L"result.docx";
			std::string error;
			EXPECT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR L"kept_settings.doc", result, work, error)) << error;
			EXPECT_TRUE(Unpack(result, work + FILE_SEPARATOR_STR L"result", error)) << error;
			return work + FILE_SEPARATOR_STR L"result" FILE_SEPARATOR_STR;
		}();
		return ReadFileBytes(dir + std::wstring(part.begin(), part.end()));
	}

	void ExpectKept(const std::string& part, std::initializer_list<const char*> texts)
	{
		const std::string xml = KeptPart(part);
		ASSERT_FALSE(xml.empty()) << part;
		for (const char* text : texts)
			EXPECT_NE(xml.find(text), std::string::npos) << part << ": " << text;
	}
}

TEST(OldWordSettings, DocumentSettings)
{
	ExpectKept("word/settings.xml", { "<w:alignBordersAndEdges/>", "<w:hideSpellingErrors/>", "<w:stylePaneSortMethod w:val=\"0002\"/>", "<w:trackRevisions/>",
		"<w:documentProtection w:edit=\"forms\" w:formatting=\"1\" w:enforcement=\"1\"/>", "<w:autoHyphenation/>", "<w:consecutiveHyphenLimit w:val=\"3\"/>",
		"<w:hyphenationZone w:val=\"425\"/>", "<w:doNotHyphenateCaps/>", "<w:defaultTableStyle ", "<w:bookFoldPrinting/>", "<w:bookFoldPrintingSheets w:val=\"8\"/>",
		"<w:drawingGridHorizontalSpacing w:val=\"101\"/>", "<w:drawingGridVerticalSpacing w:val=\"102\"/>",
		"<w:docVars><w:docVar w:name=\"first\" w:val=\"one &amp;amp; two\"/><w:docVar w:name=\"second\" w:val=\"\xC3\xA6\"/></w:docVars>",
		"<w:themeFontLang w:val=\"en-US\" w:eastAsia=\"ja-JP\"", "<w:clrSchemeMapping w:bg1=\"light1\" w:t1=\"dark1\"" });
}

TEST(OldWordSettings, CompatibilityOptions)
{
	ExpectKept("word/settings.xml", { "<w:spaceForUL/>", "<w:doNotExpandShiftReturn/>", "<w:useFELayout/>" });
	EXPECT_EQ(KeptPart("word/settings.xml").find("<w:noExtraLineSpacing/>"), std::string::npos);
}

TEST(OldWordSettings, EquationSettings)
{
	ExpectKept("word/settings.xml", { "<m:mathFont m:val=\"Cambria Math\"/><m:brkBin m:val=\"after\"/><m:brkBinSub m:val=\"+-\"/><m:smallFrac m:val=\"1\"/>"
		"<m:dispDef m:val=\"1\"/><m:lMargin m:val=\"10\"/><m:rMargin m:val=\"20\"/><m:defJc m:val=\"right\"/><m:wrapIndent m:val=\"1440\"/>"
		"<m:intLim m:val=\"undOvr\"/><m:naryLim m:val=\"subSup\"/>" });
}

TEST(OldWordSettings, ThemeWebDivisionsAndCustomXml)
{
	ExpectKept("word/theme/theme1.xml", { "ABCDEF" });
	ExpectKept("word/webSettings.xml", { "<w:div w:id=\"110\"><w:bodyDiv w:val=\"1\"/><w:marLeft w:val=\"100\"/><w:marRight w:val=\"200\"/><w:marTop w:val=\"300\"/>"
		"<w:marBottom w:val=\"400\"/><w:divBdr>", "<w:divsChild><w:div w:id=\"111\"><w:blockQuote w:val=\"1\"/><w:marLeft w:val=\"720\"/>", "<w:allowPNG/>" });
	ExpectKept("customXml/item1.xml", { "<value>kept</value>" });
	ExpectKept("customXml/itemProps1.xml", { "urn:test:data" });
	ExpectKept("word/_rels/document.xml.rels", { "Target=\"theme/theme1.xml\"", "Target=\"webSettings.xml\"", "Target=\"../customXml/item1.xml\"" });
	ExpectKept("[Content_Types].xml", { "/word/theme/theme1.xml", "/word/webSettings.xml", "/customXml/itemProps1.xml" });
}

TEST(OldWordSettings, Styles)
{
	ExpectKept("word/styles.xml", { "<w:latentStyles ", "<w:name w:val=\"heading 1\"/>", "<w:uiPriority w:val=\"42\"/><w:semiHidden/><w:unhideWhenUsed/>",
		"<w:tblStylePr w:type=\"firstRow\">", "w:fill=\"112233\"", "<w:tblStylePr w:type=\"band1Horz\">", "w:fill=\"445566\"" });
}

TEST(OldWordSettings, ListLevels)
{
	ExpectKept("word/numbering.xml", { "<w:lvlRestart w:val=\"0\"/>", "<w:isLgl/><w:suff w:val=\"space\"/>" });
}

TEST(OldWordSettings, PageParagraphAndTableProperties)
{
	ExpectKept("word/document.xml", { "<w:background w:color=\"FFFF99\">", "<w:formProt w:val=\"0\"/>", "w:sep=\"1\"", "<w:adjustRightInd w:val=\"off\"/>", "<w:textAlignment w:val=\"center\"/>",
		"w:val=\"0460\"", "w:firstRow=\"1\"", "w:lastRow=\"1\"", "w:noVBand=\"1\"", "<m:oMath>", "<w:divId w:val=\"111\"/>" });
	ExpectKept("word/footnotes.xml", { "Own separator", "w:type=\"continuationSeparator\"", " Text of the note" });
}

// A chart keeps the workbook it was made from, not only its picture
TEST(OldWordSettings, WorkbookOfAChart)
{
	const std::wstring work = GetWorkDir();
	const std::wstring result = work + FILE_SEPARATOR_STR L"result.docx";
	const std::wstring dir = work + FILE_SEPARATOR_STR L"result";
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR L"embedded_chart.doc", result, work, error)) << error;
	ASSERT_TRUE(Unpack(result, dir, error)) << error;

	const std::string xml = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"document.xml");
	const size_t object = xml.find("<o:OLEObject ");
	ASSERT_NE(object, std::string::npos) << xml;
	EXPECT_EQ(XmlAttribute(xml, "ProgID", object), "Excel.Chart.8");

	const std::string rels = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"document.xml.rels");
	const std::string target = RelTarget(rels, XmlAttribute(xml, "r:id", object));
	const std::string workbook = ReadFileBytes(dir + FILE_SEPARATOR_STR L"word" FILE_SEPARATOR_STR + std::wstring(target.begin(), target.end()));
	EXPECT_NE(workbook.find(std::string("W\0o\0r\0k\0b\0o\0o\0k\0", 16)), std::string::npos) << target;
}
