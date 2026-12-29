/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Settings, filters, rules, tables and pivot tables in files of the old Excel format. The files in
// ExampleFiles/old_formats were saved by Excel, what is expected here is what Excel itself writes for them as .xlsx.
// Only the filters in filtered_pivot.xls were added to kept_pivots.xls by a script, as [MS-XLS] describes them.

#include "common.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <map>
#include <string>
#include <vector>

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
		"iterateDelta=\"0.01\"", "fullPrecision=\"0\"", "calcOnSave=\"0\"", "calcCompleted=\"0\"", "calcId=\"191029\"" });
	ExpectNone(L"kept_settings.xls", L"workbook", { "workbookProtection" });
}

TEST(OldExcelSheets, WhatStylesInclude)
{
	// 20% - Accent1 and Percent
	ExpectKept(L"kept_settings.xls", L"styles", { "applyNumberFormat=\"0\" applyBorder=\"0\" applyAlignment=\"0\" applyProtection=\"0\"",
		"applyFont=\"0\" applyFill=\"0\" applyBorder=\"0\" applyAlignment=\"0\" applyProtection=\"0\"" });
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
	ExpectKept(L"kept_rules.xls", Sheet(30), { "sqref=\"A1:B9 D2\"", "NOT(ISERROR(SEARCH(&quot;x &quot;&quot;y&quot;&quot;, z&quot;,A1)))", "type=\"dataBar\"", "iconSet=\"3Arrows\"" });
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
	ExpectKept(L"kept_pivots.xls", L"styles", { "<dxfs count=\"2\"" });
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

namespace
{
	// The sides count in most handles: 'W' and 'H' are given per side / shorter side, 'N' as they are.
	// The size itself depends on the fonts of the computer, so it is read from the result.
	struct Handle
	{
		const char* name;
		double value;
		char side;
	};
	struct Shape
	{
		const char* preset;
		std::vector<Handle> handles;
	};

	double NumberAfter(const std::string& xml, const std::string& text)
	{
		const size_t pos = xml.find(text);
		EXPECT_NE(pos, std::string::npos) << text << " in " << xml;
		return pos == std::string::npos ? 0 : std::atof(xml.c_str() + pos + text.size());
	}

	void ExpectHandles(const std::wstring& drawing, const std::vector<Shape>& shapes)
	{
		const std::string xml = Part(L"shape_handles.xls", L"drawings" FILE_SEPARATOR_STR + drawing);
		for (const Shape& shape : shapes)
		{
			SCOPED_TRACE(shape.preset);
			const size_t end = xml.find("</a:prstGeom>", xml.find("<a:prstGeom prst=\"" + std::string(shape.preset) + "\""));
			ASSERT_NE(end, std::string::npos);
			const size_t start = xml.rfind("<a:xfrm", end);
			ASSERT_NE(start, std::string::npos);
			const std::string own = xml.substr(start, end - start);

			const double width = NumberAfter(own, "<a:ext cx=\""), height = NumberAfter(own, " cy=\"");
			ASSERT_GT(width, 0);
			ASSERT_GT(height, 0);
			for (const Handle& handle : shape.handles)
			{
				const double side = handle.side == 'W' ? width : handle.side == 'H' ? height : (std::min)(width, height);
				EXPECT_NEAR(NumberAfter(own, "name=\"" + std::string(handle.name) + "\" fmla=\"val "), handle.value * side / (std::min)(width, height), 8) << handle.name;
			}
		}
	}
}

// two proportions of each shape
TEST(OldExcelSheets, HandlesOfShapes)
{
	ExpectHandles(L"drawing1", {
		{"accentCallout1", {{"adj1", 22500, 'N'}, {"adj2", -9167, 'N'}, {"adj3", 90000, 'N'}, {"adj4", -42167, 'N'}}},
		{"bentConnector3", {{"adj1", 60000, 'N'}}},
		{"can", {{"adj", 30000, 'H'}}},
		{"curvedRightArrow", {{"adj1", 30000, 'H'}, {"adj2", 55000, 'H'}, {"adj3", 10000, 'W'}}},
		{"diamond", {}},
		{"downArrowCallout", {{"adj1", 15000, 'W'}, {"adj2", 13750, 'W'}, {"adj3", 20000, 'H'}, {"adj4", 71477, 'N'}}},
		{"foldedCorner", {{"adj", 20000, 'N'}}},
		{"hexagon", {{"adj", 15000, 'W'}}},
		{"leftArrow", {{"adj1", 60000, 'N'}, {"adj2", 27500, 'W'}}},
		{"roundRect", {{"adj", 20000, 'N'}}},
		{"smileyFace", {{"adj", 5583, 'N'}}},
		{"sun", {{"adj", 30000, 'N'}}},
		{"triangle", {{"adj", 60000, 'N'}}},
		{"wedgeRoundRectCallout", {{"adj1", -25000, 'N'}, {"adj2", 68750, 'N'}}}
	});
	ExpectHandles(L"drawing2", {
		{"accentCallout1", {{"adj1", 16875, 'N'}, {"adj2", -10000, 'N'}, {"adj3", 129375, 'N'}, {"adj4", -30667, 'N'}}},
		{"bentConnector3", {{"adj1", 45000, 'N'}}},
		{"can", {{"adj", 11250, 'H'}}},
		{"curvedRightArrow", {{"adj1", 11250, 'H'}, {"adj2", 30000, 'H'}, {"adj3", 28750, 'W'}}},
		{"diamond", {}},
		{"downArrowCallout", {{"adj1", 22500, 'W'}, {"adj2", 30000, 'W'}, {"adj3", 14375, 'H'}, {"adj4", 51981, 'N'}}},
		{"foldedCorner", {{"adj", 15000, 'N'}}},
		{"hexagon", {{"adj", 22500, 'W'}}},
		{"leftArrow", {{"adj1", 45000, 'N'}, {"adj2", 60000, 'W'}}},
		{"roundRect", {{"adj", 15000, 'N'}}},
		{"smileyFace", {{"adj", 4190, 'N'}}},
		{"sun", {{"adj", 22500, 'N'}}},
		{"triangle", {{"adj", 45000, 'N'}}},
		{"wedgeRoundRectCallout", {{"adj1", -18750, 'N'}, {"adj2", 75000, 'N'}}}
	});
}
