/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Office refuses a file, or ignores a property, when elements come in another order than the schema has.
#include "gtest/gtest.h"

#include "../Common/SchemaOrder.h"
#include "../DocxFormat/Logic/Sdt.h"
#include "../DocxFormat/Logic/SectionProperty.h"

using namespace OOX::SchemaOrder;

TEST(SchemaOrder, ChildrenGetTheOrderOfTheSchema)
{
	EXPECT_EQ(Sort(L"w:tcPr", L"<w:tcBorders><w:top w:val=\"a>b\"/></w:tcBorders><w:tcW w:w=\"1\"/>"),
		L"<w:tcW w:w=\"1\"/><w:tcBorders><w:top w:val=\"a>b\"/></w:tcBorders>");
	EXPECT_EQ(Sort(L"w:tblCellMar", L"<w:left/><w:top/><w:right/><w:bottom/>"), L"<w:top/><w:left/><w:bottom/><w:right/>");
}

TEST(SchemaOrder, UnknownElementsStayWhereTheyWere)
{
	EXPECT_EQ(Sort(L"w:tcPr", L"<w:vAlign/><x:new><w:tcW/></x:new><w:tcW/>"), L"<w:tcW/><w:vAlign/><x:new><w:tcW/></x:new>");
	EXPECT_EQ(Sort(L"w:unknown", L"<w:b/><w:a/>"), L"<w:b/><w:a/>");
}

TEST(SchemaOrder, OtherXmlIsNotChanged)
{
	for (const std::wstring sXml : { L"", L"text<w:tcW/>", L"<w:vAlign><w:tcW/>", L"<w:vAlign/></w:tcPr><w:tcW/>", L"<w:vAlign/><!-- a --><w:tcW/>", L"<w:vAlign/><w:tcW" })
		EXPECT_EQ(Sort(L"w:tcPr", sXml), sXml);
}

TEST(SchemaOrder, AllLevelsAreSorted)
{
	EXPECT_EQ(SortAll(L"<c:chart><c:pieChart><c:ser><c:val/><c:explosion/><c:idx/><c:tx><c:v>a</c:v></c:tx></c:ser><c:varyColors/></c:pieChart></c:chart><c:last/>"),
		L"<c:chart><c:pieChart><c:varyColors/><c:ser><c:idx/><c:tx><c:v>a</c:v></c:tx><c:explosion/><c:val/></c:ser></c:pieChart></c:chart><c:last/>");
}

TEST(SchemaOrder, Equations)
{
	EXPECT_EQ(SortAll(L"<m:f><m:fPr><m:ctrlPr/><m:type/></m:fPr><m:den><m:d><m:dPr><m:endChr/><m:begChr/></m:dPr><m:e>1</m:e><m:e>2</m:e></m:d></m:den><m:num/></m:f>"),
		L"<m:f><m:fPr><m:type/><m:ctrlPr/></m:fPr><m:num/><m:den><m:d><m:dPr><m:begChr/><m:endChr/></m:dPr><m:e>1</m:e><m:e>2</m:e></m:d></m:den></m:f>");
}

TEST(SchemaOrder, ContentControlProperties)
{
	XmlUtils::CXmlLiteReader reader;
	ASSERT_TRUE(reader.FromString(L"<w:sdtPr xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:id w:val=\"5\"/><w:lock w:val=\"sdtLocked\"/>"
		L"<w:temporary/><w:showingPlcHdr/><w:label w:val=\"1\"/><w:tabIndex w:val=\"2\"/><w:equation/></w:sdtPr>"));
	ASSERT_TRUE(reader.ReadNextNode());
	OOX::Logic::CSdtPr properties;
	properties.fromXML(reader);

	const std::wstring xml = properties.toXML();
	size_t last = 0;
	for (const wchar_t* name : {L"<w:id", L"<w:lock", L"<w:temporary", L"<w:showingPlcHdr", L"<w:label", L"<w:tabIndex", L"<w:equation"})
	{
		const size_t position = xml.find(name);
		ASSERT_NE(position, std::wstring::npos) << std::string(name, name + wcslen(name));
		EXPECT_GT(position, last) << std::string(name, name + wcslen(name));
		last = position;
	}
}

TEST(SchemaOrder, NoteProperties)
{
	const std::wstring content = L"<w:pos w:val=\"pageBottom\"/><w:numFmt w:val=\"lowerRoman\"/><w:numStart w:val=\"3\"/><w:numRestart w:val=\"eachSect\"/>";
	auto write = [&content](const std::wstring& name, auto properties)
	{
		XmlUtils::CXmlLiteReader reader;
		EXPECT_TRUE(reader.FromString(L"<w:" + name + L" xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\">" + content + L"</w:" + name + L">"));
		EXPECT_TRUE(reader.ReadNextNode());
		properties.fromXML(reader);

		// Attributes may be followed by a space, only the order counts
		std::wstring order;
		const std::wstring xml = properties.toXML();
		for (size_t i = xml.find(L"<w:"); i != std::wstring::npos; i = xml.find(L"<w:", i + 1))
			order += xml.substr(i + 3, xml.find_first_of(L" >", i) - i - 3) + L" ";
		return order;
	};
	EXPECT_EQ(write(L"footnotePr", OOX::Logic::CFtnProps()), L"footnotePr pos numFmt numStart numRestart ");
	EXPECT_EQ(write(L"endnotePr", OOX::Logic::CEdnProps()), L"endnotePr pos numFmt numStart numRestart ");
}
