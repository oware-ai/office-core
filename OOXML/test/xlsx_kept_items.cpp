/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// What the editor doesn't use in a workbook and in a sheet has to be in the saved file, at its place in the order that
// the format demands. Fixture: ExampleFiles/xlsx2bin/kept_items.py.

#include "common.h"

#include "../../DesktopEditor/common/File.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	// result: the folder of the saved file
	bool SaveFromEditor(std::string& workbook, std::string& sheet, std::wstring& result)
	{
		std::string error;
		const std::wstring bin    = GetWorkDir() + SEP + L"Editor.bin";
		const std::wstring saved  = GetWorkDir() + SEP + L"kept.xlsx";
		result = GetWorkDir() + SEP + L"kept";
		if (!ConvertTo(L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"kept_items.xlsx", bin, GetWorkDir(), error) ||
			!ConvertTo(bin, saved, GetWorkDir(), error) || !Unpack(saved, result, error))
		{
			ADD_FAILURE() << error;
			return false;
		}
		workbook = ReadFileBytes(result + SEP + L"xl" + SEP + L"workbook.xml");
		sheet    = ReadFileBytes(result + SEP + L"xl" + SEP + L"worksheets" + SEP + L"sheet1.xml");
		return true;
	}

	void ExpectInOrder(const std::string& xml, const std::vector<std::string>& texts)
	{
		size_t last = 0;
		for (const std::string& text : texts)
		{
			EXPECT_EQ(Count(xml, text), 1u) << text << "\n" << xml;
			const size_t pos = xml.find(text);
			if (std::string::npos == pos)
				continue;
			EXPECT_GT(pos, last) << text << " is too early\n" << xml;
			last = pos;
		}
	}
}

TEST(XlsxKeptItems, OfTheSheet)
{
	std::string workbook, sheet;
	std::wstring result;
	ASSERT_TRUE(SaveFromEditor(workbook, sheet, result));

	ExpectInOrder(sheet, {"</sheetData>", "<sheetCalcPr fullCalcOnLoad=\"1\"", "<protectedRanges", "<scenario name=\"Best case\"",
						  "<dataRef ref=\"A1:A2\" sheet=\"Second\"", "<customSheetView guid=\"{55555555-5555-5555-5555-555555555555}\"", "<pageSetup paperSize=\"9\" orientation=\"landscape\"",
						  "<mergeCells", "<phoneticPr fontId=\"0\" type=\"Hiragana\"", "<dataValidations",
						  "<customPr name=\"Add-in &amp; more\" r:id=\"", "<cellWatches", "<ignoredError sqref=\"A1:A2\" numberStoredAsText=\"1\"", "</worksheet>"});
	EXPECT_EQ(Count(sheet, "r:id="), 3u) << sheet;
	EXPECT_EQ(Count(sheet, " data="), 0u) << sheet;

	result += SEP;
	const std::string rels = ReadFileBytes(result + L"xl" + SEP + L"worksheets" + SEP + L"_rels" + SEP + L"sheet1.xml.rels");
	EXPECT_EQ(Count(rels, "/relationships/printerSettings\""), 2u) << rels;
	const std::wstring printers = result + L"xl" + SEP + L"printerSettings" + SEP;
	EXPECT_EQ(ReadFileBytes(printers + L"printerSettings1.bin"), "settings of the view");
	EXPECT_EQ(ReadFileBytes(printers + L"printerSettings2.bin"), "settings of the sheet");
	EXPECT_EQ(Count(rels, "/relationships/customProperty\""), 1u) << rels;
	const std::string types = ReadFileBytes(result + L"[Content_Types].xml");
	EXPECT_EQ(Count(types, "PartName=\"/xl/customProperty/customProperty1.bin\" ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.customProperty\""), 1u) << types;
	const std::string value = ReadFileBytes(result + L"xl" + SEP + L"customProperty" + SEP + L"customProperty1.bin");
	EXPECT_EQ(value.size(), 36u);
	EXPECT_EQ(value.substr(0, 4), std::string("v\0a\0", 4));
}

TEST(XlsxKeptItems, OfRowsAndColumns)
{
	std::string workbook, sheet;
	std::wstring result;
	ASSERT_TRUE(SaveFromEditor(workbook, sheet, result));

	ExpectInOrder(sheet, {"<sheetFormatPr defaultRowHeight=\"15\" thickBottom=\"1\" x14ac:dyDescent=\"0.25\"/>", " phonetic=\"1\"",
						  "<row r=\"1\" thickBot=\"1\" x14ac:dyDescent=\"0.25\">", "<row r=\"2\" thickTop=\"1\" ph=\"1\" x14ac:dyDescent=\"14.4\">"});
}

TEST(XlsxKeptItems, DialogSheets)
{
	std::string workbook, sheet;
	std::wstring result;
	ASSERT_TRUE(SaveFromEditor(workbook, sheet, result));
	ExpectInOrder(workbook, {"name=\"Kept\"", "name=\"Second\"", "name=\"Dialog\""});
	const std::string types = ReadFileBytes(result + SEP + L"[Content_Types].xml");
	EXPECT_EQ(Count(types, "spreadsheetml.dialogsheet+xml\""), 1u) << types;
}

TEST(XlsxKeptItems, OfTheWorkbook)
{
	std::string workbook, sheet;
	std::wstring result;
	ASSERT_TRUE(SaveFromEditor(workbook, sheet, result));

	ExpectInOrder(workbook, {"</sheets>", "<functionGroup name=\"Ours\"", "comment=\"What it is for\"", "<calcPr", "<oleSize ref=\"A1:B2\"",
							 "<customWorkbookView name=\"My view\"", "<webPublishing allowPng=\"1\"", "</workbook>"});

	EXPECT_EQ(Count(workbook, "<workbookPr "), 1u) << workbook;
	for (const char* attribute : {" codeName=\"Book\"", " defaultThemeVersion=\"166925\"", " filterPrivacy=\"1\"", " showObjects=\"placeholders\"", " saveExternalLinkValues=\"0\""})
		EXPECT_EQ(Count(workbook, attribute), 1u) << attribute << "\n" << workbook;

	// The view has to name a sheet of the saved file
	const std::string attribute = " activeSheetId=\"";
	const size_t pos = workbook.find(attribute);
	ASSERT_NE(pos, std::string::npos) << workbook;
	const size_t start = pos + attribute.size();
	EXPECT_EQ(Count(workbook, " sheetId=\"" + workbook.substr(start, workbook.find('"', start) - start) + "\""), 1u) << workbook;
}

// A default theme that nothing refers to used to be written beside the theme of the workbook
TEST(XlsxKeptItems, OneTheme)
{
	std::string error;
	const std::wstring bin    = GetWorkDir() + SEP + L"Editor.bin";
	const std::wstring saved  = GetWorkDir() + SEP + L"theme.xlsx";
	const std::wstring result = GetWorkDir() + SEP + L"theme";
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" + SEP + L"xlsb2xlsx" + SEP + L"simple1.xlsx", bin, GetWorkDir(), error) &&
				ConvertTo(bin, saved, GetWorkDir(), error) && Unpack(saved, result, error)) << error;

	const std::wstring theme = result + SEP + L"xl" + SEP + L"theme" + SEP;
	EXPECT_FALSE(NSFile::CFileBinary::Exists(theme + L"theme.xml"));
	EXPECT_TRUE(NSFile::CFileBinary::Exists(theme + L"theme1.xml"));
}
