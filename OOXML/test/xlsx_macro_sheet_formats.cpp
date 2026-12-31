/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The editor can't show macro sheets, they are kept as they are. The cells name their formats by number, and in the
// saved file the formats have other numbers. Fixture: ExampleFiles/xlsx2bin/macro_sheet_formats.py.

#include "common.h"

#include "../../Common/OfficeFileFormats.h"
#include "../XlsxFormat/Styles/KeptStyles.h"

#include <gtest/gtest.h>

#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	bool Has(const std::string& xml, const std::string& text)
	{
		return std::string::npos != xml.find(text);
	}
	// The element with this number in the list
	std::string GetItem(const std::string& xml, const std::string& list, const std::string& name, const std::string& number)
	{
		size_t pos = xml.find("<" + list + " ");
		const size_t end = xml.find("</" + list + ">", pos);
		if (std::string::npos == pos || number.empty())
			return "no " + list;
		for (int n = std::stoi(number); n >= 0; --n)
		{
			do
				pos = xml.find("<" + name, pos + 1);
			while (std::string::npos != pos && std::string::npos == std::string(" />").find(xml[pos + name.size() + 1]));
			if (pos >= end)
				return "no " + name + " " + number;
		}
		const size_t tag = xml.find('>', pos);
		return '/' == xml[tag - 1] ? xml.substr(pos, tag + 1 - pos) : xml.substr(pos, xml.find("</" + name + ">", pos) - pos);
	}
	std::string GetFormat(const std::string& sheet, const std::string& tag, const std::string& attribute, const std::string& styles)
	{
		return GetItem(styles, "cellXfs", "xf", XmlAttribute(sheet, attribute, sheet.find(tag)));
	}
}

TEST(XlsxMacroSheet, KeepsItsFormats)
{
	const std::wstring dir = GetWorkDir() + SEP;
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"macro_sheet_formats.xlsm", dir + L"Editor.bin", GetWorkDir(), error)) << error;
	ASSERT_TRUE(ConvertTo(dir + L"Editor.bin", dir + L"saved.xlsm", AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET, AVS_OFFICESTUDIO_FILE_SPREADSHEET_XLSM,
						  GetWorkDir(), error)) << error;
	ASSERT_TRUE(Unpack(dir + L"saved.xlsm", dir + L"result", error)) << error;
	const std::wstring xl = dir + L"result" + SEP + L"xl" + SEP;
	const std::string styles = ReadFileBytes(xl + L"styles.xml");
	const std::string sheet = ReadFileBytes(xl + L"macrosheets" + SEP + L"sheet1.xml");

	const std::string cell = GetFormat(sheet, "<c r=\"A1\"", "s", styles);
	EXPECT_TRUE(Has(GetItem(styles, "fonts", "font", XmlAttribute(cell, "fontId", 0)), "\"Verdana\"")) << cell;
	EXPECT_TRUE(Has(GetItem(styles, "fills", "fill", XmlAttribute(cell, "fillId", 0)), "FF112233")) << cell;
	EXPECT_TRUE(Has(GetItem(styles, "borders", "border", XmlAttribute(cell, "borderId", 0)), "\"double\"")) << cell;
	EXPECT_TRUE(Has(cell, "horizontal=\"center\"")) << cell;
	EXPECT_TRUE(Has(styles, "<numFmt numFmtId=\"" + XmlAttribute(cell, "numFmtId", 0) + "\" formatCode=\"0.000&quot; kg&quot;\"")) << cell << styles;

	for (const auto& place : {std::make_pair("<row r=\"1\"", "s"), std::make_pair("<col ", "style")})
	{
		const std::string format = GetFormat(sheet, place.first, place.second, styles);
		EXPECT_TRUE(Has(GetItem(styles, "fills", "fill", XmlAttribute(format, "fillId", 0)), "FF445566")) << place.first << format;
	}
	EXPECT_TRUE(Has(sheet, " customFormat=\"1\"")) << sheet;

	const std::string named = GetFormat(sheet, "<c r=\"A2\"", "s", styles);
	EXPECT_EQ(XmlAttribute(named, "numFmtId", 0), "9");
	EXPECT_EQ(XmlAttribute(styles, "xfId", styles.find("<cellStyle name=\"Macro text\"")), XmlAttribute(named, "xfId", 0)) << styles;
	EXPECT_TRUE(Has(sheet, "<c r=\"B2\"/>")) << "There is no such format: " << sheet;
	EXPECT_TRUE(Has(GetItem(styles, "dxfs", "dxf", XmlAttribute(sheet, "dxfId", 0)), "FF13579B")) << sheet << styles;
}

TEST(XlsxMacroSheet, FormatsInAnotherWorkbook)
{
	using namespace OOX::Spreadsheet;
	const std::wstring xmlns = L"<styleSheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">";
	CStyles from(NULL), to(NULL);
	ASSERT_TRUE(CStylesCopy::FromXml(xmlns + L"<numFmts count=\"1\"><numFmt numFmtId=\"164\" formatCode=\"0.0\"/></numFmts>"
		L"<fonts count=\"2\"><font><sz val=\"11\"/></font><font><b/><sz val=\"8\"/></font></fonts>"
		L"<cellStyleXfs count=\"2\"><xf fontId=\"0\"/><xf fontId=\"1\"/></cellStyleXfs>"
		L"<cellXfs count=\"3\"><xf fontId=\"0\" xfId=\"0\"/><xf fontId=\"1\" numFmtId=\"164\" xfId=\"1\"/><xf fontId=\"1\" numFmtId=\"14\" xfId=\"0\"/></cellXfs>"
		L"<cellStyles count=\"2\"><cellStyle name=\"Standard\" xfId=\"0\" builtinId=\"0\"/><cellStyle name=\"Mine\" xfId=\"1\"/></cellStyles></styleSheet>", from));
	ASSERT_TRUE(CStylesCopy::FromXml(xmlns + L"<numFmts count=\"1\"><numFmt numFmtId=\"164\" formatCode=\"0.00\"/></numFmts>"
		L"<fonts count=\"1\"><font><sz val=\"20\"/></font></fonts><cellStyleXfs count=\"3\"><xf fontId=\"0\"/><xf fontId=\"0\"/><xf fontId=\"0\"/></cellStyleXfs>"
		L"<cellXfs count=\"1\"><xf fontId=\"0\" xfId=\"0\"/></cellXfs>"
		L"<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"2\" builtinId=\"0\"/></cellStyles></styleSheet>", to));

	CStylesCopy copy(from, to);
	EXPECT_EQ(copy.CopyCellFormat(1), 1);
	EXPECT_EQ(copy.CopyCellFormat(2), 2);
	EXPECT_EQ(copy.CopyCellFormat(1), 1) << "Only once";
	EXPECT_EQ(copy.CopyCellFormat(7), -1);
	EXPECT_EQ(copy.CopyDifferentialFormat(0), -1);
	const std::wstring xml = CStylesCopy::ToXml(to);
	EXPECT_NE(xml.find(L"<numFmt numFmtId=\"165\" formatCode=\"0.0\""), std::wstring::npos) << "The number was taken";
	EXPECT_NE(xml.find(L"<xf fontId=\"1\" numFmtId=\"165\" xfId=\"3\"/>"), std::wstring::npos) << "With a style of its own";
	EXPECT_NE(xml.find(L"<xf fontId=\"1\" numFmtId=\"14\" xfId=\"2\"/>"), std::wstring::npos) << "With the normal style of the other workbook";
	EXPECT_EQ(to.m_oFonts->m_arrItems.size(), 2u);
	EXPECT_EQ(to.m_oCellStyles->m_arrItems.size(), 2u);
}
