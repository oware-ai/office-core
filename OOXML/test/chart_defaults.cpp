/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */

#include "gtest/gtest.h"

#include "../../DesktopEditor/common/Directory.h"
#include "../XlsxFormat/Chart/ChartDefaults.h"
#include "../XlsxFormat/Chart/ChartSerialize.h"

using namespace OOX::Spreadsheet;

namespace
{
	std::wstring GetChart(const std::wstring& content)
	{
		return L"<?xml version=\"1.0\"?><!-- <c:chart> --><c:chartSpace xmlns:c=\"c\" a='>'>" + content + L"</c:chartSpace>";
	}
}

TEST(ChartDefaults, Office2007)
{
	EXPECT_EQ(ChartDefaults::Fill(GetChart(L"<c:roundedCorners val=\"1\"/><c:chart><c:legend/><c:plotArea><c:barChart><c:ser><c:idx val=\"0\"/>"
		L"<c:dLbls><c:showVal val=\"1\"/></c:dLbls></c:ser></c:barChart><c:valAx></c:valAx></c:plotArea></c:chart>"), true),
		GetChart(L"<c:roundedCorners val=\"1\"/><c:chart><c:legend><c:overlay val=\"0\"/></c:legend><c:plotArea><c:barChart><c:ser><c:idx val=\"0\"/>"
		L"<c:dLbls><c:showVal val=\"1\"/><c:showLegendKey val=\"0\"/><c:showCatName val=\"0\"/><c:showSerName val=\"0\"/><c:showPercent val=\"0\"/>"
		L"<c:showBubbleSize val=\"0\"/></c:dLbls><c:invertIfNegative val=\"0\"/></c:ser><c:varyColors val=\"0\"/></c:barChart>"
		L"<c:valAx><c:delete val=\"0\"/></c:valAx></c:plotArea><c:autoTitleDeleted val=\"0\"/><c:plotVisOnly val=\"0\"/><c:showDLblsOverMax val=\"0\"/>"
		L"</c:chart><c:date1904 val=\"0\"/>"));
}

TEST(ChartDefaults, OtherVersions)
{
	EXPECT_EQ(ChartDefaults::Fill(GetChart(L"<c:chart><c:legend/><c:lineChart><c:ser/></c:lineChart><c:catAx/><c:valAx><c:delete val=\"0\"/></c:valAx></c:chart>"), false),
		GetChart(L"<c:chart><c:legend/><c:lineChart><c:ser><c:smooth val=\"1\"/></c:ser></c:lineChart><c:catAx><c:delete val=\"1\"/></c:catAx>"
		L"<c:valAx><c:delete val=\"0\"/></c:valAx></c:chart><c:date1904 val=\"1\"/>"));
}

TEST(ChartDefaults, LeavesTheRestAlone)
{
	const std::wstring content = L"<c:date1904 val=\"0\"/><c:chart><c:dLbls><c:delete val=\"1\"/></c:dLbls><x:catAx/><c:t><![CDATA[<c:catAx/>]]> a > b</c:t></c:chart>";
	EXPECT_EQ(ChartDefaults::Fill(GetChart(content), false), GetChart(content));
	EXPECT_EQ(ChartDefaults::Fill(L"<chartSpace><catAx/></chartSpace>", false), L"<chartSpace><catAx><delete val=\"1\"/></catAx><date1904 val=\"1\"/></chartSpace>") << "Without a prefix";
	for (const wchar_t* xml : {L"", L"text", L"<c:other/>", L"<c:chartSpace>", L"<c:chartSpace", L"</c:chartSpace>"})
		EXPECT_TRUE(ChartDefaults::Fill(xml, true).empty()) << "The caller reads the file itself";
}

TEST(ChartDefaults, TitleOfASingleSeries)
{
	const auto HasTitle = [](const std::wstring& title, const std::wstring& series, bool is2007)
	{
		return std::wstring::npos != ChartDefaults::Fill(GetChart(L"<c:chart>" + title + L"<c:plotArea><c:pieChart>" + series + L"</c:pieChart></c:plotArea></c:chart>"), is2007)
			.find(L"<c:title><c:overlay val=\"0\"/></c:title>");
	};
	const std::wstring shown = L"<c:autoTitleDeleted val=\"0\"/>", named = L"<c:ser><c:tx><c:v>A</c:v></c:tx></c:ser>";
	EXPECT_TRUE(HasTitle(shown, named, false));
	EXPECT_TRUE(HasTitle(L"", named, true));
	EXPECT_FALSE(HasTitle(L"", named, false)) << "Left out is deleted in all but Office 2007";
	EXPECT_FALSE(HasTitle(L"<c:autoTitleDeleted/>", named, true));
	EXPECT_FALSE(HasTitle(L"<c:autoTitleDeleted val=\"1\"/>", named, true));
	EXPECT_FALSE(HasTitle(shown, named + named, false));
	EXPECT_FALSE(HasTitle(shown, L"<c:ser/>", false)) << "Without a name";
	EXPECT_FALSE(HasTitle(shown, L"<c:ser><c:tx><c:v></c:v></c:tx><c:cat><c:strRef><c:strCache><c:pt><c:v>B</c:v></c:pt></c:strCache></c:strRef></c:cat></c:ser>", false))
		<< "An empty name, the category doesn't count";
	EXPECT_TRUE(HasTitle(shown, L"<c:ser><c:tx><c:strRef><c:f>A1</c:f><c:strCache><c:ptCount val=\"1\"/><c:pt idx=\"0\"><c:v>A</c:v></c:pt></c:strCache></c:strRef></c:tx></c:ser>", false));
	EXPECT_FALSE(HasTitle(shown, L"<c:ser><c:tx><c:strRef><c:f>A1</c:f><c:strCache><c:pt idx=\"0\"><c:v/></c:pt></c:strCache></c:strRef></c:tx></c:ser>", false));
	EXPECT_FALSE(HasTitle(L"<c:title><c:layout/></c:title>" + shown, named, false)) << "Has a title of its own";
}

TEST(ChartDefaults, VersionOfTheFile)
{
	// Other tests change the temporary folder of NSFile
	const std::string temp = testing::TempDir();
	const std::wstring directory = NSDirectory::CreateDirectoryWithUniqueName(std::wstring(temp.begin(), temp.end()));
	ASSERT_FALSE(directory.empty());
	const std::wstring chart = directory + L"/word/charts/chart1.xml";
	NSDirectory::CreateDirectories(directory + L"/word/charts");
	NSDirectory::CreateDirectories(directory + L"/docProps");
	EXPECT_FALSE(ChartDefaults::Is2007(chart)) << "Without a version";
	NSFile::CFileBinary::SaveToFile(directory + L"/docProps/app.xml", L"<Properties><AppVersion>12.0000</AppVersion></Properties>");
	EXPECT_TRUE(ChartDefaults::Is2007(chart));
	NSFile::CFileBinary::SaveToFile(directory + L"/docProps/app.xml", L"<Properties><AppVersion>16.0300</AppVersion></Properties>");
	EXPECT_FALSE(ChartDefaults::Is2007(chart));
	NSDirectory::DeleteDirectory(directory);
}

TEST(ChartSerialize, OptionalPartsCanBeMissing)
{
	NSStringUtils::CStringBuilder surface, axis;
	CT_Surface3DChart().toXML(L"c:surface3DChart", surface);
	EXPECT_EQ(surface.GetData(), L"<c:surface3DChart></c:surface3DChart>");
	CT_ValAx().toXML(L"c:valAx", axis);
	EXPECT_EQ(axis.GetData().find(L"c:scaling"), std::wstring::npos) << "A null pointer was used here";
}
