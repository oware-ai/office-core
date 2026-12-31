/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// xlsx -> Editor.bin -> xlsx keeps chart sheets. The editor has only worksheets, so x2t has to turn them back.

#include "common.h"

#include "../../Common/OfficeFileFormats.h"
#include "../../DesktopEditor/common/Directory.h"
#include "../XlsxFormat/Worksheets/ChartSheetXml.h"

#include <gtest/gtest.h>

TEST(ChartSheet, StaysAChartSheet)
{
	const std::wstring workDir = GetWorkDir();
	const std::wstring bin = workDir + FILE_SEPARATOR_STR + L"Editor.bin";
	const std::wstring result = workDir + FILE_SEPARATOR_STR + L"result.xlsx";
	const std::wstring part = L"xl" FILE_SEPARATOR_STR L"chartsheets" FILE_SEPARATOR_STR L"sheet1.xml";
	std::wstring source;
	ASSERT_TRUE(EditXlsxPart(L"ExampleFiles" FILE_SEPARATOR_STR L"xlsx2xlsb" FILE_SEPARATOR_STR L"simple2.xlsx", part,
							 "zoomScale=\"117\"", "zoomScale=\"85\"", source));
	for (const wchar_t* name : {L"open", L"save"})
		NSDirectory::CreateDirectory(workDir + FILE_SEPARATOR_STR + name);
	ASSERT_EQ(0, ConvertFile(CreateParamsFile(source, bin, workDir + FILE_SEPARATOR_STR + L"open", 0, AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET)));
	ASSERT_EQ(0, ConvertFile(CreateParamsFile(bin, result, workDir + FILE_SEPARATOR_STR + L"save", AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET,
											  AVS_OFFICESTUDIO_FILE_SPREADSHEET_XLSX)));

	std::string error;
	const std::wstring dir = workDir + FILE_SEPARATOR_STR + L"result";
	ASSERT_TRUE(Unpack(result, dir, error)) << error;
	const std::string sheet = ReadFileBytes(dir + FILE_SEPARATOR_STR + L"xl" FILE_SEPARATOR_STR L"chartsheets" FILE_SEPARATOR_STR L"sheet1.xml");
	EXPECT_NE(std::string::npos, sheet.find("<chartsheet ")) << sheet;
	EXPECT_NE(std::string::npos, sheet.find("</chartsheet>")) << sheet;
	EXPECT_NE(std::string::npos, sheet.find("zoomScale=\"85\"")) << sheet;
	EXPECT_NE(std::string::npos, sheet.find("zoomToFit=\"1\"")) << sheet;
	EXPECT_EQ(std::string::npos, sheet.find("sheetData")) << sheet;

	const std::string rels = ReadFileBytes(dir + FILE_SEPARATOR_STR + L"xl" FILE_SEPARATOR_STR L"chartsheets" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"sheet1.xml.rels");
	EXPECT_FALSE(RelTarget(rels, XmlAttribute(sheet, "r:id", sheet.find("<drawing"))).empty()) << rels;
	const std::string workbookRels = ReadFileBytes(dir + FILE_SEPARATOR_STR + L"xl" FILE_SEPARATOR_STR L"_rels" FILE_SEPARATOR_STR L"workbook.xml.rels");
	EXPECT_NE(std::string::npos, workbookRels.find("relationships/chartsheet\"")) << workbookRels;
	const std::string types = ReadFileBytes(dir + FILE_SEPARATOR_STR + L"[Content_Types].xml");
	EXPECT_NE(std::string::npos, types.find("spreadsheetml.chartsheet+xml")) << types;
}

TEST(ChartSheet, OnlyWhatAChartSheetCanHave)
{
	EXPECT_EQ(OOX::Spreadsheet::ChartSheetXml::FromWorksheet(L"<?xml version=\"1.0\"?><worksheet xmlns=\"urn:m\">"
		L"<sheetPr codeName=\"a&amp;b\" filterMode=\"1\"><tabColor rgb=\"FF00FF00\"/><outlinePr/></sheetPr>"
		L"<sheetViews><sheetView showGridLines=\"0\" zoomScale=\"90\" workbookViewId=\"0\"><selection/></sheetView></sheetViews><sheetFormatPr/><sheetData/><scenarios/>"
		L"<customSheetViews><customSheetView guid=\"{1}\" zoomToFit=\"1\"/></customSheetViews>"
		L"<pageSetup orientation=\"landscape\" scale=\"50\" r:id=\"rId1\"/><webPublishItems count=\"1\"/></worksheet>", false),
		L"<?xml version=\"1.0\"?><chartsheet xmlns=\"urn:m\"><sheetPr codeName=\"a&amp;b\"><tabColor rgb=\"FF00FF00\"></tabColor></sheetPr>"
		L"<sheetViews><sheetView workbookViewId=\"0\" zoomScale=\"90\"/></sheetViews>"
		L"<customSheetViews><customSheetView guid=\"{1}\" zoomToFit=\"1\"></customSheetView></customSheetViews>"
		L"<pageSetup orientation=\"landscape\" r:id=\"rId1\"/><webPublishItems count=\"1\"></webPublishItems></chartsheet>");
	EXPECT_TRUE(OOX::Spreadsheet::ChartSheetXml::FromWorksheet(L"<other/>", false).empty());
}
