/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// Office refuses a file, or ignores a property, when elements come in another order than the schema has.
#include "gtest/gtest.h"

#include "../Common/SchemaOrder.h"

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
