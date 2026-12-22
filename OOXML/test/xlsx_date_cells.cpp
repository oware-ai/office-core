/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Cells of type "d" (t="d"): the value is an ISO 8601 date, e.g. <c t="d"><v>2024-03-15</v></c>. Editor.bin and xlsb
// have no date type and store a date as its serial number. The reader for Editor.bin (opening a file in the editor)
// kept no value for such a cell, so it came back empty; the xlsb writer had no record for it, so the cell was dropped,
// and with a formula the conversion aborted. Both now store the serial number in the workbook's date system, and
// keep the text of a value that is no date.

#include "common.h"

#include "../../Common/OfficeFileFormats.h"
#include "../../DesktopEditor/common/Directory.h"

#include <gtest/gtest.h>

#if !defined(_WIN32)
#include <unistd.h>
#endif

#include <filesystem>
#include <fstream>
#include <iterator>
#include <regex>
#include <string>
#include <vector>

namespace
{
	const std::wstring kSimple =
		L"ExampleFiles" FILE_SEPARATOR_STR L"xlsx2xlsb" FILE_SEPARATOR_STR L"simple1.xlsx";
	const std::wstring kSheetXml = L"xl" FILE_SEPARATOR_STR L"worksheets" FILE_SEPARATOR_STR L"sheet1.xml";
	const std::wstring kWorkbookXml = L"xl" FILE_SEPARATOR_STR L"workbook.xml";

	const char* const kRow =
		"<sheetData><row r=\"1\">"
		"<c r=\"A1\" t=\"d\"><v>2024-03-15</v></c>"
		"<c r=\"B1\" t=\"d\"><v>2024-03-15T12:30:00</v></c>"
		"<c r=\"C1\" t=\"d\"><v>1899-12-31T06:00:00</v></c>"
		"<c r=\"D1\" t=\"d\"><v>not a date</v></c>"
		"<c r=\"E1\" t=\"d\"><v>1900-02-29</v></c>"
		"<c r=\"F1\" t=\"d\"><f>DATE(2024,3,15)</f><v>2024-03-15</v></c>"
		"<c r=\"G1\" t=\"d\"/>"
		"<c r=\"H1\" t=\"d\"><v>1900-01-31</v></c>"
		"<c r=\"I1\"><v>7</v></c>"
		"<c r=\"J1\" t=\"d\"><v>01:34:00.00000000000154875</v></c>"
		"</row></sheetData>";

	std::string ReadAll(const std::wstring& path)
	{
		std::ifstream file(std::filesystem::path(path), std::ios::binary);
		return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
	}

	struct Cell
	{
		bool found = false;
		std::string type;     // the t attribute, "" when there is none
		std::string value;    // the text of <v>, "" when there is none
		bool formula = false; // has an <f> element
	};

	struct Sheet
	{
		std::string sheet;
		std::vector<std::string> strings; // the shared strings, as plain text

		Cell Get(const std::string& ref) const
		{
			Cell cell;
			const std::regex re("<c r=\"" + ref + "\"([^>]*?)(/>|>([\\s\\S]*?)</c>)");
			std::smatch m;
			if (!std::regex_search(sheet, m, re))
				return cell;
			cell.found = true;
			const std::string attrs = m[1].str();
			std::smatch t;
			if (std::regex_search(attrs, t, std::regex(" t=\"([^\"]*)\"")))
				cell.type = t[1].str();
			const std::string body = m[3].str();
			std::smatch v;
			// <v> may carry xml:space="preserve" (text with spaces); an inline string keeps its text in <is><t>.
			if (std::regex_search(body, v, std::regex("<v[^>]*>([^<]*)</v>")))
				cell.value = v[1].str();
			else if (std::regex_search(body, v, std::regex("<is>[\\s\\S]*?<t[^>]*>([^<]*)</t>")))
				cell.value = v[1].str();
			cell.formula = body.find("<f") != std::string::npos;
			return cell;
		}
		// The text a string cell shows.
		std::string Text(const std::string& ref) const
		{
			const Cell cell = Get(ref);
			if (cell.type == "s")
			{
				const size_t index = std::stoul(cell.value);
				return index < strings.size() ? strings[index] : "<no shared string " + cell.value + ">";
			}
			return cell.value;
		}
	};

	bool Read(const std::wstring& xlsx, Sheet& result)
	{
		const std::wstring dir = GetWorkDir() + FILE_SEPARATOR_STR + L"unpacked";
		std::string error;
		if (!Unpack(xlsx, dir, error))
		{
			ADD_FAILURE() << error;
			return false;
		}
		result.sheet = ReadAll(dir + FILE_SEPARATOR_STR + kSheetXml);
		const std::string shared = ReadAll(dir + FILE_SEPARATOR_STR L"xl" FILE_SEPARATOR_STR L"sharedStrings.xml");
		const std::regex si("<si>([\\s\\S]*?)</si>");
		const std::regex text("<t[^>]*>([^<]*)</t>");
		for (std::sregex_iterator it(shared.begin(), shared.end(), si), end; it != end; ++it)
		{
			const std::string item = (*it)[1].str();
			std::string plain;
			for (std::sregex_iterator jt(item.begin(), item.end(), text); jt != end; ++jt)
				plain += (*jt)[1].str();
			result.strings.push_back(plain);
		}
		return !result.sheet.empty();
	}

	// The fixture with kRow as its sheet data (and workbookPr date1904="1" when bDate1904).
	bool MakeSource(bool bDate1904, std::wstring& source)
	{
		std::wstring edited;
		if (!EditXlsxPart(kSimple, kSheetXml, "<sheetData>[\\s\\S]*</sheetData>|<sheetData/>", kRow, edited))
			return false;
		if (!bDate1904)
		{
			source = edited;
			return true;
		}
		return EditXlsxPart(edited, kWorkbookXml, "<workbookPr[^>]*/>", "<workbookPr date1904=\"1\"/>", source);
	}

	// xlsx -> Editor.bin -> xlsx: what opening the file in the editor and saving it gives.
	bool ThroughTheEditor(bool bDate1904, Sheet& result)
	{
		std::wstring source;
		if (!MakeSource(bDate1904, source))
			return false;
		const std::wstring dir = GetWorkDir();
		const std::wstring bin = dir + FILE_SEPARATOR_STR + L"Editor.bin";
		const std::wstring xlsx = dir + FILE_SEPARATOR_STR + L"result.xlsx";
		// One x2t temp dir per step: both steps unpack into <temp>/xlsx_unpacked.
		const std::wstring openTemp = dir + FILE_SEPARATOR_STR + L"open";
		const std::wstring saveTemp = dir + FILE_SEPARATOR_STR + L"save";
		NSDirectory::CreateDirectory(openTemp);
		NSDirectory::CreateDirectory(saveTemp);
		int code = ConvertFile(CreateParamsFile(source, bin, openTemp, 0, AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET));
		if (code != 0)
		{
			ADD_FAILURE() << "xlsx -> Editor.bin: x2t returned " << code;
			return false;
		}
		code = ConvertFile(CreateParamsFile(bin, xlsx, saveTemp, AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET,
											AVS_OFFICESTUDIO_FILE_SPREADSHEET_XLSX));
		if (code != 0)
		{
			ADD_FAILURE() << "Editor.bin -> xlsx: x2t returned " << code;
			return false;
		}
		return Read(xlsx, result);
	}

	// xlsx -> xlsb -> xlsx. The xlsx -> xlsb leg runs in a death-test child with a time limit: it aborted on a date
	// cell with a formula, which must fail this test, not the whole suite.
	void ThroughXlsb(bool bDate1904, Sheet& result)
	{
#if GTEST_HAS_DEATH_TEST && !defined(_WIN32)
		std::wstring source;
		ASSERT_TRUE(MakeSource(bDate1904, source));
		const std::wstring toXlsbDir = GetWorkDir();
		const std::wstring xlsb = toXlsbDir + FILE_SEPARATOR_STR + L"source.xlsb";
		ASSERT_EXIT(
			{
				alarm(30);
				std::string childError;
				_exit(ConvertTo(source, xlsb, toXlsbDir, childError) ? 0 : 1);
			},
			::testing::ExitedWithCode(0), "");
		const std::wstring toXlsxDir = GetWorkDir();
		const std::wstring xlsx = toXlsxDir + FILE_SEPARATOR_STR + L"result.xlsx";
		std::string error;
		ASSERT_TRUE(ConvertTo(xlsb, xlsx, toXlsxDir, error)) << error;
		ASSERT_TRUE(Read(xlsx, result));
#else
		GTEST_SKIP() << "needs death tests";
#endif
	}

	// A number cell with the value `expected`.
	void ExpectNumber(const Sheet& sheet, const std::string& ref, double expected)
	{
		const Cell cell = sheet.Get(ref);
		ASSERT_TRUE(cell.found) << ref << " missing:\n" << sheet.sheet;
		EXPECT_TRUE(cell.type.empty() || cell.type == "n") << ref << " has type " << cell.type;
		ASSERT_FALSE(cell.value.empty()) << ref << " has no value";
		EXPECT_NEAR(expected, std::stod(cell.value), 1e-9) << ref << " = " << cell.value;
	}

	// A string cell that shows `expected`.
	void ExpectText(const Sheet& sheet, const std::string& ref, const std::string& expected)
	{
		const Cell cell = sheet.Get(ref);
		ASSERT_TRUE(cell.found) << ref << " missing:\n" << sheet.sheet;
		EXPECT_TRUE(cell.type == "s" || cell.type == "str" || cell.type == "inlineStr") << ref << " has type " << cell.type;
		EXPECT_EQ(expected, sheet.Text(ref)) << ref;
	}

	void ExpectTheValues(const Sheet& sheet)
	{
		ExpectNumber(sheet, "A1", 45366);
		ExpectNumber(sheet, "B1", 45366 + 12.5 / 24);
		ExpectNumber(sheet, "C1", 0.25);         // a time of day alone (1899-12-31 is day 0)
		ExpectText(sheet, "D1", "not a date");
		ExpectText(sheet, "E1", "1900-02-29");   // no such day
		ExpectNumber(sheet, "F1", 45366);
		EXPECT_TRUE(sheet.Get("F1").formula) << "F1 lost its formula";
		ExpectNumber(sheet, "H1", 31);           // before 1900-03-01, Excel counts from 1899-12-31
		ExpectNumber(sheet, "I1", 7);
		ExpectNumber(sheet, "J1", 94.0 / 1440);  // a time of day alone, as Excel writes it
		const Cell empty = sheet.Get("G1");
		ASSERT_TRUE(empty.found) << "G1 missing:\n" << sheet.sheet;
		EXPECT_TRUE(empty.value.empty()) << "G1 = " << empty.value;
	}
}

TEST(XlsxDateCells, KeepsTheValuesInTheEditor)
{
	Sheet sheet;
	ASSERT_TRUE(ThroughTheEditor(false, sheet));
	ExpectTheValues(sheet);
}

TEST(XlsxDateCells, KeepsTheValuesInXlsb)
{
	Sheet sheet;
	ASSERT_NO_FATAL_FAILURE(ThroughXlsb(false, sheet));
	if (IsSkipped())
		return;
	ExpectTheValues(sheet);
}

// In the 1904 date system the serial numbers count from 1904-01-01; earlier dates stay text.
TEST(XlsxDateCells, UsesThe1904DateSystemInTheEditor)
{
	Sheet sheet;
	ASSERT_TRUE(ThroughTheEditor(true, sheet));
	ExpectNumber(sheet, "A1", 45366 - 1462);
	ExpectText(sheet, "H1", "1900-01-31");
	ExpectNumber(sheet, "J1", 94.0 / 1440);
}

TEST(XlsxDateCells, UsesThe1904DateSystemInXlsb)
{
	Sheet sheet;
	ASSERT_NO_FATAL_FAILURE(ThroughXlsb(true, sheet));
	if (IsSkipped())
		return;
	ExpectNumber(sheet, "A1", 45366 - 1462);
	ExpectText(sheet, "H1", "1900-01-31");
	ExpectNumber(sheet, "J1", 94.0 / 1440);
}
