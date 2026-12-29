/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Extensions of a chart are saved as they are in the file, with the values that the editor changed.
// Fixture: ExampleFiles/xlsx2bin/chart_extensions.py.

#include "common.h"
#include "../DocxFormat/Drawing/DrawingExt.h"
#include "../XlsxFormat/Chart/ChartSerialize.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;
	const std::wstring C15 = L" xmlns:c15=\"http://schemas.microsoft.com/office/drawing/2012/chart\"";

	void ReadExtensions(const std::wstring& xml, OOX::Drawing::COfficeArtExtensionList& list)
	{
		XmlUtils::CXmlLiteReader reader;
		ASSERT_TRUE(reader.FromString(L"<c:extLst xmlns:c=\"http://schemas.openxmlformats.org/drawingml/2006/chart\"" + C15 + L">" + xml + L"</c:extLst>"));
		ASSERT_TRUE(reader.ReadNextNode());
		list.fromXML(reader);
	}
}

TEST(XlsxChartExtensions, AreSavedAgain)
{
	const std::wstring work = GetWorkDir(), bin = work + SEP + L"Editor.bin", saved = work + SEP + L"saved.xlsx", dir = work + SEP + L"saved";
	std::string error;
	ASSERT_TRUE(ConvertTo(L"ExampleFiles" + SEP + L"xlsx2bin" + SEP + L"chart_extensions.xlsx", bin, work, error)) << error;
	ASSERT_TRUE(ConvertTo(bin, saved, work, error)) << error;
	ASSERT_TRUE(Unpack(saved, dir, error)) << error;
	const std::string xml = ReadFileBytes(dir + SEP + L"xl" + SEP + L"charts" + SEP + L"chart1.xml");

	EXPECT_EQ(Count(xml, "<c16:uniqueId "), 3u) << xml;
	EXPECT_EQ(Count(xml, "<c14:invertSolidFillFmt"), 2u) << "Color of negative values";
	EXPECT_EQ(Count(xml, "<c15:filteredBarSeries"), 2u) << "Hidden series";
	EXPECT_EQ(Count(xml, "<c15:fullRef"), 1u) << "Cells without the filter";
	EXPECT_EQ(Count(xml, "wedgeRectCallout"), 1u);
	EXPECT_EQ(Count(xml, "<c15:leaderLines"), 1u);
	EXPECT_EQ(Count(xml, "<c15:showDataLabelsRange "), 2u);
	EXPECT_EQ(Count(xml, "<c15:datalabelsRange>"), 1u);
	EXPECT_EQ(Count(xml, "<c15:f>&apos;R &amp; D&apos;!$B$1:$B$3</c15:f>"), 1u) << xml;
	EXPECT_EQ(Count(xml, "<c15:layout>"), 1u);
	EXPECT_EQ(Count(xml, "type=\"CELLRANGE\""), 1u);

	const std::string style = ReadFileBytes(dir + SEP + L"xl" + SEP + L"charts" + SEP + L"style1.xml");
	EXPECT_EQ(Count(style, "<cs:chartArea mods=\"allowNoFillOverride allowNoLineOverride\">"), 1u) << style;
	EXPECT_EQ(Count(style, "<cs:lnRef mods=\"ignoreCSTransforms\""), 1u) << style;
	EXPECT_EQ(Count(style, " mods="), 2u) << style;
	EXPECT_EQ(Count(style, "<cs:lineWidthScale>1.5</cs:lineWidthScale>"), 1u) << style;
	EXPECT_EQ(Count(style, " val=\"BC00FF\"/>"), 1u) << "Half of the light is not half of the value. " << style;
}

TEST(XlsxChartExtensions, TakeTheValuesOfTheEditor)
{
	OOX::Drawing::COfficeArtExtensionList list;
	// The editor writes what it knows, and the extension of the file
	ASSERT_NO_FATAL_FAILURE(ReadExtensions(L"<c:ext uri=\"{02D57815-91ED-43cb-92C2-25804820EDAC}\"><c15:datalabelsRange><c15:f>New!$A$1</c15:f></c15:datalabelsRange></c:ext>"
		L"<c:ext uri=\"{02D57815-91ED-43cb-92C2-25804820EDAC}\"><c15:datalabelsRange><c15:f>Old!$A$1</c15:f></c15:datalabelsRange><c15:other/></c:ext>", list));
	ASSERT_EQ(list.m_arrExt.size(), 2u);
	list.m_arrExt[0]->m_sKeptXml.clear();
	list.m_arrExt[1]->m_oChartFiltering.reset();

	const std::wstring xml = list.toXMLWithNS(L"c:");
	EXPECT_EQ(xml.find(L"Old!"), std::wstring::npos);
	EXPECT_NE(xml.find(L"<c15:datalabelsRange><c15:f>New!$A$1</c15:f></c15:datalabelsRange><c15:other/></c:ext></c:extLst>"), std::wstring::npos);
	EXPECT_EQ(xml.find(L"<c:ext "), xml.rfind(L"<c:ext ")) << "One extension";
}

TEST(XlsxChartExtensions, SizeOfALabelFromTheEditor)
{
	const std::wstring space = L"xmlns:c=\"http://schemas.openxmlformats.org/drawingml/2006/chart\"" + C15;
	XmlUtils::CXmlLiteReader reader;
	ASSERT_TRUE(reader.FromString(L"<c:dLbl " + space + L"><c:idx val=\"0\"/><c:layout><c:manualLayout><c:x val=\"0.1\"/><c:y val=\"0.2\"/><c:w val=\"0.3\"/><c:h val=\"0.4\"/></c:manualLayout></c:layout>"
		L"<c:showVal val=\"1\"/><c:extLst><c:ext uri=\"{CE6537A1-D6FC-4f65-9D91-7224C49458BB}\"><c15:layout/><c15:other/></c:ext></c:extLst></c:dLbl>"));
	ASSERT_TRUE(reader.ReadNextNode());
	OOX::Spreadsheet::CT_DLbl label;
	label.fromXML(reader);

	NSStringUtils::CStringBuilder writer;
	label.toXML(L"c:dLbl", writer);
	const std::wstring xml = writer.GetData();
	const size_t ext = xml.find(L"<c:extLst>");
	ASSERT_NE(ext, std::wstring::npos);
	EXPECT_NE(xml.find(L"<c:x "), std::wstring::npos);
	EXPECT_GT(xml.find(L"<c:w "), ext);
	EXPECT_LT(xml.find(L"<c:w "), xml.find(L"<c15:other/>"));
	EXPECT_EQ(xml.find(L"<c15:layout"), xml.rfind(L"<c15:layout"));
}
