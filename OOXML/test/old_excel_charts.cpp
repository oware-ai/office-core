/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Charts in files of the old Excel format. Excel 2007 and later write what the old records can't hold beside them.
// ExampleFiles/old_formats/kept_charts.xls was saved by Excel. In edited_charts.xls one line of the last chart has
// another color in the old record only, as if a program that doesn't know the newer records had changed it.

#include "common.h"

#include <gtest/gtest.h>

#include <initializer_list>
#include <map>
#include <string>

namespace
{
	std::string Chart(const std::wstring& file, int number)
	{
		static std::map<std::wstring, std::wstring> converted; // one conversion of a file for all tests

		if (converted.find(file) == converted.end())
		{
			const std::wstring work = GetWorkDir();
			const std::wstring result = work + FILE_SEPARATOR_STR L"result.xlsx";
			std::string error;
			EXPECT_TRUE(ConvertTo(L"ExampleFiles" FILE_SEPARATOR_STR L"old_formats" FILE_SEPARATOR_STR + file, result, work, error)) << error;
			EXPECT_TRUE(Unpack(result, work + FILE_SEPARATOR_STR L"result", error)) << error;
			converted[file] = work + FILE_SEPARATOR_STR L"result" FILE_SEPARATOR_STR L"xl" FILE_SEPARATOR_STR L"charts" FILE_SEPARATOR_STR L"chart";
		}
		return ReadFileBytes(converted[file] + std::to_wstring(number) + L".xml");
	}

	void ExpectKept(int number, std::initializer_list<const char*> texts)
	{
		const std::string xml = Chart(L"kept_charts.xls", number);
		ASSERT_FALSE(xml.empty()) << number;
		for (const char* text : texts)
			EXPECT_NE(xml.find(text), std::string::npos) << "chart " << number << ": " << text;
	}

	void ExpectNone(int number, std::initializer_list<const char*> texts)
	{
		const std::string xml = Chart(L"kept_charts.xls", number);
		for (const char* text : texts)
			EXPECT_EQ(xml.find(text), std::string::npos) << "chart " << number << ": " << text;
	}
}

TEST(OldExcelCharts, SeriesOrderAndFormulas)
{
	ExpectKept(1, { "<c:date1904 val=\"1\"/>", "<c:idx val=\"2\"/><c:order val=\"0\"/>", "<c:idx val=\"0\"/><c:order val=\"1\"/>", "<c:idx val=\"1\"/><c:order val=\"2\"/>",
		"A&amp;B x" });
}

TEST(OldExcelCharts, KindsOfCharts)
{
	ExpectKept(2, { "<c:lineChart><c:grouping val=\"percentStacked\"/>" });
	ExpectKept(4, { "<c:pie3DChart>", "<c:rotX val=\"40\"/><c:hPercent val=\"60\"/><c:rotY val=\"120\"/><c:rAngAx val=\"0\"/><c:perspective val=\"50\"/>" });
	ExpectKept(5, { "<c:surfaceChart><c:wireframe val=\"0\"/>" });
	ExpectKept(6, { "<c:radarChart><c:radarStyle val=\"standard\"/>", "<c:tickLblPos val=\"none\"/>" });
	ExpectKept(7, { "<c:stockChart>", "<c:upDownBars><c:gapWidth val=\"90\"/>" });
	ExpectKept(13, { "<c:rotY val=\"50\"/>", "<c:rAngAx val=\"0\"/>", "<c:serAx>" });
}

TEST(OldExcelCharts, Axes)
{
	ExpectKept(8, { "<c:max val=\"12.75\"/><c:min val=\"-5.5\"/>", "<c:majorUnit val=\"2.5\"/><c:minorUnit val=\"0.5\"/>", "<c:custUnit val=\"12.5\"/>", "Per box" });
	ExpectKept(9, { "<c:dateAx>", "formatCode=\"yyyy\\-mm\" sourceLinked=\"0\"", "<c:baseTimeUnit val=\"months\"/><c:majorUnit val=\"3\"/><c:majorTimeUnit val=\"months\"/>" });
	ExpectNone(1, { "tickLblSkip", "tickMarkSkip", "hPercent" });
}

TEST(OldExcelCharts, LabelsLegendTrendlinesAndErrorBars)
{
	ExpectKept(3, { "<c:legendEntry><c:idx val=\"1\"/><c:delete val=\"1\"/>", "<c:legendEntry><c:idx val=\"3\"/><c:delete val=\"1\"/>" });
	ExpectKept(10, { "My poly &amp; co", "<c:trendlineType val=\"poly\"/><c:order val=\"3\"/>", "<c:backward val=\"0.25\"/><c:intercept val=\"2.5\"/>", "formatCode=\"0.0000\"" });
	ExpectKept(11, { "<c:errValType val=\"cust\"/>", "<c:numLit>", "<c:v>1.5</c:v>", "<c:v>0.25</c:v>" });
	ExpectKept(12, { "<c:idx val=\"0\"/><c:delete val=\"1\"/>", "Own &lt;text&gt;", "formatCode=\"0.000\"", "<c:x val=\"0.05\"/><c:y val=\"-0.1\"/>" });
	ExpectKept(14, { "Fixed &amp; name", "<c:v>2.123456789</c:v>" });
}

TEST(OldExcelCharts, FormatsOfNewerVersions)
{
	ExpectKept(15, { "<a:gradFill rotWithShape=\"1\">", "<a:schemeClr val=\"accent1\">", "<a:alpha val=\"60000\">", "prst=\"dkUpDiag\"", "<a:srgbClr val=\"C00000\">" });
}

// The newer record doesn't describe the line any more, which Excel sees by its checksum
TEST(OldExcelCharts, FormatsChangedByAnOlderProgram)
{
	const std::string xml = Chart(L"edited_charts.xls", 15);
	EXPECT_NE(xml.find("<a:srgbClr val=\"0000FF\"/></a:solidFill><a:prstDash val=\"lgDash\"/>"), std::string::npos);
	EXPECT_EQ(xml.find("C00000"), std::string::npos);
	EXPECT_NE(xml.find("<a:gs pos=\"39999\"><a:srgbClr val=\"FFFF00\"><a:alpha val=\"83999\"/>"), std::string::npos);
	EXPECT_NE(xml.find("prst=\"dkUpDiag\""), std::string::npos); // the other series is as it was
}
