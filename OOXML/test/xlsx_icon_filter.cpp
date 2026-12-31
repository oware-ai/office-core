/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Filters by the icon of a cell, and sorting by an icon or by a list of the user, go through Editor.bin
#include <filesystem>
#include <fstream>

#include "gtest/gtest.h"

#include "common.h"
#include "../../Common/OfficeFileFormats.h"
#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/common/File.h"

namespace
{
	const std::string c_sX14 = " xmlns:x14=\"http://schemas.microsoft.com/office/spreadsheetml/2009/9/main\"";

	void RoundTrip(const std::string& sFilter, std::string& sXml)
	{
		std::wstring sEdited;
		ASSERT_TRUE(TransformXlsxPart(L"ExampleFiles" FILE_SEPARATOR_STR L"xlsx2xlsb" FILE_SEPARATOR_STR L"simple2.xlsx", L"xl/worksheets/sheet1.xml", [&](const std::string&)
		{
			return "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?><worksheet xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\">"
				   "<sheetData><row r=\"1\"><c r=\"A1\"><v>1</v></c></row></sheetData>" + sFilter + "</worksheet>";
		}, sEdited));

		const std::wstring sDir = GetWorkDir() + FILE_SEPARATOR_STR;
		const std::wstring sBin = sDir + L"Editor.bin", sResult = sDir + L"result.xlsx";
		NSDirectory::CreateDirectory(sDir + L"open");
		NSDirectory::CreateDirectory(sDir + L"save");
		std::string sError;
		ASSERT_TRUE(ConvertTo(sEdited, sBin, 0, AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET, sDir + L"open", sError)) << sError;
		ASSERT_TRUE(ConvertTo(sBin, sResult, AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET, AVS_OFFICESTUDIO_FILE_SPREADSHEET_XLSX, sDir + L"save", sError)) << sError;
		ASSERT_TRUE(Unpack(sResult, sDir + L"result", sError)) << sError;
		std::ifstream oFile(std::filesystem::path(sDir + L"result" FILE_SEPARATOR_STR L"xl" FILE_SEPARATOR_STR L"worksheets" FILE_SEPARATOR_STR L"sheet1.xml"), std::ios::binary);
		sXml.assign(std::istreambuf_iterator<char>(oFile), std::istreambuf_iterator<char>());
	}
	void ExpectKept(const std::string& sFilter)
	{
		std::string sXml;
		ASSERT_NO_FATAL_FAILURE(RoundTrip(sFilter, sXml));
		EXPECT_NE(std::string::npos, sXml.find(sFilter)) << sXml;
	}
}

TEST(XlsxIconFilter, IconFilterIsKept)
{
	ExpectKept("<autoFilter ref=\"A1:C5\"><filterColumn colId=\"0\"><iconFilter iconSet=\"3Arrows\" iconId=\"1\"/></filterColumn>"
			   "<filterColumn colId=\"1\"><iconFilter iconSet=\"3Arrows\"/></filterColumn><filterColumn colId=\"2\" hiddenButton=\"1\"></filterColumn></autoFilter>");
}

TEST(XlsxIconFilter, SortSettingsAreKept)
{
	ExpectKept("<sortState ref=\"A2:C5\"><sortCondition ref=\"A2:A5\" customList=\"low,middle &amp; high\"/>"
			   "<sortCondition sortBy=\"icon\" ref=\"B2:B5\" iconSet=\"3Arrows\" iconId=\"2\"/></sortState>");
}

// The icons that Excel 2010 added are in extensions
TEST(XlsxIconFilter, NewerIconsStayInTheirExtension)
{
	ExpectKept("<autoFilter ref=\"A1:C5\"><filterColumn colId=\"0\"><extLst><ext uri=\"{filter}\"" + c_sX14 + "><x14:iconFilter iconSet=\"3Stars\" iconId=\"0\"/></ext></extLst></filterColumn>"
			   "<sortState ref=\"A2:C5\"><sortCondition ref=\"B2:B5\"/><extLst><ext uri=\"{sort}\"" + c_sX14 + "><x14:sortCondition sortBy=\"icon\" ref=\"A2:A5\" iconSet=\"3Stars\" iconId=\"0\"/></ext></extLst></sortState></autoFilter>");
}

// Icons of Excel 2010 and values with more than 255 characters are in the choice of mc:AlternateContent
TEST(XlsxIconFilter, FiltersInAlternateContent)
{
	const std::string sStart = "<mc:AlternateContent xmlns:mc=\"http://schemas.openxmlformats.org/markup-compatibility/2006\"><mc:Choice Requires=\"x14\"" + c_sX14 + ">";
	const std::string sEnd = "</mc:Choice><mc:Fallback/></mc:AlternateContent>", sLong(300, 'a');
	ExpectKept("<autoFilter ref=\"A1:C5\"><filterColumn colId=\"0\">" + sStart + "<x14:iconFilter iconSet=\"3Stars\" iconId=\"1\"/>" + sEnd + "</filterColumn>"
			   "<filterColumn colId=\"1\">" + sStart + "<x14:customFilters and=\"1\"><x14:customFilter operator=\"notEqual\" val=\"" + sLong + "\"/>"
			   "<x14:customFilter operator=\"equal\" val=\"b*\"/></x14:customFilters>" + sEnd + "</filterColumn>"
			   "<filterColumn colId=\"2\"><filters><filter val=\"b\"/>" + sStart + "<x14:filter val=\"" + sLong + "\"/>" + sEnd + "</filters></filterColumn></autoFilter>");

	// Nothing that is known in the choice; and "equal" is the operator if there is none
	std::string sXml;
	ASSERT_NO_FATAL_FAILURE(RoundTrip("<autoFilter ref=\"A1:C5\"><filterColumn colId=\"0\"><mc:AlternateContent xmlns:mc=\"http://schemas.openxmlformats.org/markup-compatibility/2006\">"
		"<mc:Choice Requires=\"x99\" xmlns:x99=\"urn:other\"><x99:other/></mc:Choice><mc:Fallback><customFilters><customFilter val=\"c*\"/></customFilters></mc:Fallback></mc:AlternateContent>"
		"</filterColumn></autoFilter>", sXml));
	EXPECT_NE(std::string::npos, sXml.find("<filterColumn colId=\"0\"><customFilters><customFilter operator=\"equal\" val=\"c*\"/></customFilters></filterColumn>")) << sXml;
}

// Without it the borders of a rule's format are drawn between its cells
TEST(XlsxIconFilter, BordersAroundAllCellsOfARule)
{
	std::wstring sEdited;
	ASSERT_TRUE(EditXlsxPart(L"ExampleFiles" FILE_SEPARATOR_STR L"xlsx2xlsb" FILE_SEPARATOR_STR L"simple2.xlsx", L"xl/styles.xml", "<dxfs[^>]*/>|<dxfs[^>]*>[\\s\\S]*</dxfs>",
		"<dxfs count=\"1\"><dxf><border outline=\"0\"><left style=\"thin\"><color rgb=\"FFFF0000\"/></left></border></dxf></dxfs>", sEdited));
	const std::wstring sDir = GetWorkDir() + FILE_SEPARATOR_STR;
	std::string sError;
	ASSERT_TRUE(ConvertTo(sEdited, sDir + L"Editor.bin", 0, AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET, sDir, sError)) << sError;
	ASSERT_TRUE(ConvertTo(sDir + L"Editor.bin", sDir + L"result.xlsx", AVS_OFFICESTUDIO_FILE_CANVAS_SPREADSHEET, AVS_OFFICESTUDIO_FILE_SPREADSHEET_XLSX, sDir, sError)) << sError;
	ASSERT_TRUE(Unpack(sDir + L"result.xlsx", sDir + L"result", sError)) << sError;
	const std::string sXml = ReadFileBytes(sDir + L"result" FILE_SEPARATOR_STR L"xl" FILE_SEPARATOR_STR L"styles.xml");
	EXPECT_NE(std::string::npos, sXml.find("<border outline=\"0\">")) << sXml;
}
