/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// How a form control moves and sizes with the cells is in its anchor, and the other way round in its VML: there the
// elements say what it does NOT do. Its label is in the VML too. Files from Excel 2007 have only the VML. Fixture: ExampleFiles/xlsx2bin/control_placement.py.

#include "common.h"

#include "../../DesktopEditor/common/File.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

TEST(XlsxControlPlacement, SurvivesTheEditor)
{
	const std::wstring SEP = FILE_SEPARATOR_STR;
	const std::wstring work = GetWorkDir();
	const std::wstring bin = work + SEP + L"Editor.bin", saved = work + SEP + L"saved.xlsx", result = work + SEP + L"saved";
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"control_placement.xlsx", bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, saved, work, error)) << error;
	ASSERT_TRUE(Unpack(saved, result, error)) << error;

	const std::string sheet = ReadFileBytes(result + SEP + L"xl" + SEP + L"worksheets" + SEP + L"sheet1.xml");
	const std::string vml   = ReadFileBytes(result + SEP + L"xl" + SEP + L"drawings" + SEP + L"vmlDrawing1.vml");

	const std::string FIXED = "<anchor>", MOVES = "<anchor moveWithCells=\"1\">", SIZES = "<anchor moveWithCells=\"1\" sizeWithCells=\"1\">";
	// What Excel says about each
	const std::vector<std::pair<std::string, std::string>> controls = {
		{"anchor_vml", FIXED}, {"anchorM_vml", MOVES}, {"anchorZ_vml", SIZES}, {"anchorMZ_vml", SIZES},
		{"anchor_vmlM", FIXED}, {"anchor_vmlZ", FIXED}, {"anchor_vmlMZ", FIXED}, {"anchorM_vmlZ", MOVES}, {"anchorM_vmlMZ", MOVES}, {"anchorMZ_vmlMZ", SIZES},
		{"X_vml", SIZES}, {"X_vmlM", SIZES}, {"X_vmlZ", MOVES}, {"X vmlMZ", FIXED}};
	for (const auto& control : controls)
	{
		const size_t start = sheet.find("name=\"" + control.first + "\"");
		ASSERT_NE(start, std::string::npos) << control.first << "\n" << sheet;
		const size_t anchor = sheet.find("<anchor", start);
		EXPECT_EQ(sheet.substr(anchor, sheet.find('>', anchor) + 1 - anchor), control.second) << control.first;

		const std::string id = "_x0000_s" + XmlAttribute(sheet, "shapeId", sheet.rfind("<control ", start));
		const size_t shape = vml.find("id='" + id + "'");
		ASSERT_NE(shape, std::string::npos) << id << "\n" << vml;
		const std::string data = vml.substr(shape, vml.find("</v:shape>", shape) - shape);
		EXPECT_EQ(Count(data, "<x:MoveWithCells/>"), control.second == FIXED ? 1u : 0u) << control.first << data;
		EXPECT_EQ(Count(data, "<x:SizeWithCells/>"), control.second == SIZES ? 0u : 1u) << control.first << data;

		const std::string label = "anchorM_vml" == control.first ? "<div style=\"text-align:center\"><font face=\"Arial\" size=\"200\" color=\"#ff0000\"><b>Q&amp;A</b></font></div>"
								: "anchorZ_vml" == control.first ? "<i><u>under</u></i>"
								: ">" + control.first + "<";
		EXPECT_EQ(Count(data, label), 1u) << control.first << data;

		if ("anchor_vml" == control.first)
		{
			for (const char* setting : {"dde=\"1\"", "uiObject=\"1\"", "cf=\"bitmap\"", "linkedCell=\"A1\"", "listFillRange=\"B1:B3\""})
				EXPECT_EQ(Count(sheet.substr(start, anchor - start), setting), 1u) << setting;
		}
		if ("X_vml" != control.first)
			continue;
		EXPECT_EQ(Count(data, "<x:Checked>2</x:Checked>"), 1u) << data;
		for (const char* setting : {"<x:PrintObject>False</x:PrintObject>", "<x:Locked>False</x:Locked>", "<x:Disabled/>", "<x:RecalcAlways/>",
									"<x:VTEdit>2</x:VTEdit>", "<x:ListItem>R&amp;D</x:ListItem><x:ListItem>Sales</x:ListItem>"})
			EXPECT_EQ(Count(data, setting), 1u) << setting << data;
		EXPECT_EQ(Count(data, "&amp;L"), 1u) << "The name of the sheet stays valid XML\n" << data;
		const std::string settings = sheet.substr(start, anchor - start);
		EXPECT_EQ(Count(settings, "macro=\"[0]!Run\""), 1u) << settings;
		EXPECT_EQ(Count(settings, "locked=\"0\""), 1u) << settings;
		EXPECT_EQ(Count(settings, "print=\"0\""), 1u) << settings;
		EXPECT_EQ(Count(settings, "disabled=\"1\""), 1u) << settings;
	}
	std::string properties;
	for (int i = 1; i <= 14; ++i)
		properties += ReadFileBytes(result + SEP + L"xl" + SEP + L"ctrlProps" + SEP + L"ctrlProp" + std::to_wstring(i) + L".xml");
	EXPECT_EQ(Count(properties, "checked=\"Mixed\""), 1u) << properties;
	EXPECT_EQ(Count(properties, "objectType=\"CheckBox\""), 14u) << properties;
}
