/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Settings, filters, rules, tables and pivot tables in files of the old Excel format. The files in
// ExampleFiles/old_formats were saved by Excel, what is expected here is what Excel itself writes for them as .xlsx.
// Only the filters in filtered_pivot.xls were added to kept_pivots.xls by a script, as [MS-XLS] describes them.

#include "common.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <map>
#include <string>

namespace
{
	std::string Part(const std::wstring& file, const std::wstring& part)
	{
		static std::map<std::wstring, std::wstring> converted; // one conversion of a file for all tests

		if (converted.find(file) == converted.end())
		{
			const std::wstring work = GetWorkDir();
			const std::wstring result = work + FILE_SEPARATOR_STR L"result.xlsx";
			std::string error;
			EXPECT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR + file, result, work, error)) << error;
			EXPECT_TRUE(Unpack(result, work + FILE_SEPARATOR_STR L"result", error)) << error;
			converted[file] = work + FILE_SEPARATOR_STR L"result" FILE_SEPARATOR_STR L"xl" FILE_SEPARATOR_STR;
		}
		return ReadFileBytes(converted[file] + part + L".xml");
	}

	void ExpectKept(const std::wstring& file, const std::wstring& part, std::initializer_list<const char*> texts)
	{
		const std::string xml = Part(file, part);
		ASSERT_FALSE(xml.empty());
		for (const char* text : texts)
			EXPECT_NE(xml.find(text), std::string::npos) << std::string(part.begin(), part.end()) << ": " << text;
	}

	void ExpectNone(const std::wstring& file, const std::wstring& part, std::initializer_list<const char*> texts)
	{
		const std::string xml = Part(file, part);
		ASSERT_FALSE(xml.empty());
		for (const char* text : texts)
			EXPECT_EQ(xml.find(text), std::string::npos) << std::string(part.begin(), part.end()) << ": " << text;
	}

	std::wstring Sheet(int number)
	{
		return L"worksheets" FILE_SEPARATOR_STR L"sheet" + std::to_wstring(number);
	}
	std::wstring Pivot(int number)
	{
		return L"pivotTables" FILE_SEPARATOR_STR L"pivotTable" + std::to_wstring(number);
	}
}
TEST(OldExcelSheets, WorkbookSettings)
{
	ExpectKept(L"kept_settings.xls", L"workbook", { "showObjects=\"placeholders\"", "backupFile=\"1\"", "saveExternalLinkValues=\"0\"", "updateLinks=\"never\"",
		"hidePivotFieldList=\"1\"", "showBorderUnselectedTables=\"0\"", "calcMode=\"manual\"", "refMode=\"R1C1\"", "iterate=\"1\"", "iterateCount=\"37\"",
		"iterateDelta=\"0.01\"", "fullPrecision=\"0\"", "calcOnSave=\"0\"" });
	ExpectNone(L"kept_settings.xls", L"workbook", { "workbookProtection" });
}

TEST(OldExcelSheets, ViewsAndProtection)
{
	ExpectKept(L"kept_settings.xls", Sheet(1), { "headings=\"1\"", "gridLines=\"1\"", "fitToHeight=\"0\"", "scaleWithDoc=\"0\"", "alignWithMargins=\"0\"" });
	ExpectKept(L"kept_settings.xls", Sheet(2), { "view=\"pageLayout\"", "zoomScaleNormal=\"120\"", "formatCells=\"0\"", "insertRows=\"0\"", "sort=\"0\"" });
	ExpectKept(L"kept_settings.xls", Sheet(3), { "view=\"pageBreakPreview\"", "zoomScaleNormal=\"110\"", "password=\"CC1A\"", "selectLockedCells=\"1\"", "autoFilter=\"0\"", "pivotTables=\"0\"" });
	ExpectKept(L"kept_settings.xls", Sheet(4), { "zoomScaleSheetLayoutView=\"90\"", "selectUnlockedCells=\"1\"" });
}

TEST(OldExcelSheets, Filters)
{
	ExpectKept(L"kept_rules.xls", Sheet(4), { "<filters blank=\"1\">", "<filter val=\"delta\"/>" });
	ExpectKept(L"kept_rules.xls", Sheet(10), { "<customFilters and=\"1\">", "operator=\"greaterThanOrEqual\" val=\"2\"", "operator=\"lessThan\" val=\"7.25\"" });
	ExpectKept(L"kept_rules.xls", Sheet(13), { "operator=\"notEqual\" val=\"b*\"", "operator=\"notEqual\" val=\"?elta\"" });
	ExpectKept(L"kept_rules.xls", Sheet(14), { "<top10", "val=\"4\"", "filterVal=\"8\"" });
	ExpectKept(L"kept_rules.xls", Sheet(15), { "top=\"0\"", "percent=\"1\"", "val=\"25\"", "filterVal=\"3\"" });
	ExpectKept(L"kept_rules.xls", Sheet(16), { "type=\"aboveAverage\"" });
	ExpectKept(L"kept_rules.xls", Sheet(20), { "type=\"lastYear\"" });
	ExpectKept(L"kept_rules.xls", Sheet(21), { "dateTimeGrouping=\"month\"", "day=\"17\"", "dateTimeGrouping=\"year\"" });
	ExpectKept(L"kept_rules.xls", Sheet(23), { "<colorFilter", "cellColor=\"0\"" });
	ExpectKept(L"kept_rules.xls", Sheet(24), { "iconSet=\"3Arrows\"", "iconId=\"1\"" });
	ExpectKept(L"kept_rules.xls", Sheet(25), { "colId=\"1\" hiddenButton=\"1\"" });
}

TEST(OldExcelSheets, Sorting)
{
	ExpectKept(L"kept_rules.xls", Sheet(26), { "caseSensitive=\"1\"", "ref=\"A2:D13\"", "descending=\"1\"" });
	ExpectKept(L"kept_rules.xls", Sheet(27), { "customList=\"Sun,Mon,Tue,Wed,Thu,Fri,Sat\"", "sortBy=\"cellColor\"", "sortBy=\"fontColor\"", "sortBy=\"icon\"" });
}

TEST(OldExcelSheets, Rules)
{
	ExpectKept(L"kept_rules.xls", Sheet(29), { "$A1&gt;AVERAGE($A$1:$A$9)", "rank=\"7\"", "rank=\"15\"", "bottom=\"1\"", "type=\"uniqueValues\"", "type=\"duplicateValues\"",
		"aboveAverage=\"0\"", "stopIfTrue=\"1\"" });
	ExpectKept(L"kept_rules.xls", Sheet(30), { "sqref=\"A1:B9 D2\"", "NOT(ISERROR(SEARCH(\"x \"\"y\"\", z\",A1)))", "type=\"dataBar\"", "iconSet=\"3Arrows\"" });
	ExpectNone(L"kept_rules.xls", Sheet(30), { "showValue=\"0\"" });
}

TEST(OldExcelSheets, FormatsOfRules)
{
	// names that the format doesn't know make Excel refuse the file
	ExpectNone(L"kept_rules.xls", L"styles", { "patternType=\"pct", "val=\"700\"" });
}

TEST(OldExcelSheets, Tables)
{
	const std::wstring table = L"tables" FILE_SEPARATOR_STR L"table";

	ExpectKept(L"kept_rules.xls", table + L"1", { "comment=\"A note\"", "totalsRowLabel=\"Total &amp; more\"", "totalsRowFunction=\"stdDev\"", "totalsRowFunction=\"countNums\"",
		"MAX(C2:C12)-MIN(C2:C12)", "B2*2+$B$2", "ref=\"A2:D12\"", "hiddenButton=\"1\"", "dataCellStyle=\"Comma\"", "TableStyleLight9", "showFirstColumn=\"1\"" });
	ExpectKept(L"kept_rules.xls", table + L"2", { "headerRowCount=\"0\"", "B1*2+$B$2", "TableStyleMedium2" });
}

TEST(OldExcelSheets, PivotTables)
{
	ExpectKept(L"kept_pivots.xls", Pivot(2), { "name=\"flags\"", "asteriskTotals=\"1\"", "showHeaders=\"0\"", "showDrill=\"0\"", "printDrill=\"1\"", "showDataTips=\"0\"", "indent=\"3\"" });
	ExpectKept(L"kept_pivots.xls", Pivot(13), { "name=\"formats\"", "<formats count=\"2\">", "<pivotArea", "labelOnly=\"1\"", "field=\"0\"" });
	ExpectKept(L"kept_pivots.xls", Pivot(14), { "name=\"chosen\"", "h=\"1\"" });
}

TEST(OldExcelSheets, FiltersOfPivotTables)
{
	ExpectNone(L"kept_pivots.xls", Pivot(14), { "<filters" });
	ExpectKept(L"filtered_pivot.xls", Pivot(14), { "<filters count=\"4\">",
		"<filter fld=\"0\" type=\"captionBeginsWith\" evalOrder=\"-1\" id=\"1\" stringValue1=\"No\"><autoFilter ref=\"A1\"><filterColumn colId=\"0\"><customFilters><customFilter val=\"No*\"/>",
		"type=\"count\" evalOrder=\"-1\" id=\"2\" iMeasureFld=\"0\"", "<top10 val=\"2\" filterVal=\"2\"/>",
		"type=\"valueBetween\" evalOrder=\"-1\" id=\"3\" iMeasureFld=\"0\" stringValue1=\"10\" stringValue2=\"20.5\"",
		"<customFilters and=\"1\"><customFilter operator=\"greaterThanOrEqual\" val=\"10\"/><customFilter operator=\"lessThanOrEqual\" val=\"20.5\"/>",
		"type=\"thisMonth\"", "<dynamicFilter type=\"thisMonth\"/>" });
}

// Without lists of values nothing separates the rows
TEST(OldExcelSheets, RowsOfPivotCachesWithoutLists)
{
	ExpectKept(L"plain_pivot.xls", L"pivotCache" FILE_SEPARATOR_STR L"pivotCacheRecords1", { "<r><n v=\"8\"/><n v=\"9\"/></r><r><n v=\"178\"/><n v=\"87\"/></r>" });
	ExpectKept(L"plain_pivot.xls", L"pivotCache" FILE_SEPARATOR_STR L"pivotCacheDefinition1", { "minValue=\"8\" maxValue=\"178\"", "minValue=\"9\" maxValue=\"87\"" });
}
