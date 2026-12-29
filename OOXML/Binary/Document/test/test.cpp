/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */

#include "gtest/gtest.h"

#include "../BinWriter/KeptXml.h"

// Child elements that the binary format has no types for are sent to the editor as XML and come back unchanged.
namespace
{
	template<typename TPr> TPr Parse(const std::wstring& xml)
	{
		TPr pr;
		XmlUtils::CXmlLiteReader reader;
		EXPECT_TRUE(reader.FromString(BinDocxRW::KeptXml::AddNamespaces(xml)));
		EXPECT_TRUE(reader.ReadNextNode());
		pr.fromXML(reader);
		return pr;
	}
	template<typename TPr> std::vector<std::wstring> GetItems(const TPr& pr)
	{
		std::vector<std::wstring> items;
		BinDocxRW::KeptXml::ForEachXml(pr, [&](const std::wstring& xml) { items.push_back(xml); });
		return items;
	}
	// All children come back when they are the only ones, so none of them is lost or mixed up with another
	template<typename TPr> void CheckChildren(const std::wstring& tag, const std::vector<std::wstring>& children)
	{
		std::wstring xml = L"<w:" + tag + L">";
		for (const std::wstring& child : children)
			xml += child;
		xml += L"</w:" + tag + L">";

		const TPr source = Parse<TPr>(xml);
		const std::vector<std::wstring> items = GetItems(source);
		EXPECT_EQ(items.size(), children.size());

		TPr result;
		for (const std::wstring& item : items)
			BinDocxRW::KeptXml::Read(result, item);
		EXPECT_EQ(result.toXML(), source.toXML());
		EXPECT_EQ(GetItems(result), items);
	}
}

TEST(KeptXml, RunProperties)
{
	CheckChildren<OOX::Logic::CRunProperty>(L"rPr", {
		L"<w:outline/>", L"<w:shadow/>", L"<w:emboss/>", L"<w:imprint/>", L"<w:noProof/>", L"<w:webHidden/>",
		L"<w:effect w:val=\"shimmer\"/>", L"<w:bdr w:val=\"single\" w:sz=\"4\" w:space=\"0\" w:color=\"FF0000\"/>",
		L"<w:fitText w:val=\"1440\" w:id=\"7\"/>", L"<w:em w:val=\"dot\"/>",
		L"<w:eastAsianLayout w:id=\"1\" w:combine=\"1\" w:vertCompress=\"1\"/>", L"<w:specVanish/>",
		L"<w14:stylisticSets><w14:styleSet w14:id=\"4\"/><w14:styleSet w14:id=\"7\"/></w14:stylisticSets>"});
}

TEST(KeptXml, ParagraphProperties)
{
	CheckChildren<OOX::Logic::CParagraphProperty>(L"pPr", {
		L"<w:suppressAutoHyphens/>", L"<w:kinsoku w:val=\"0\"/>", L"<w:wordWrap w:val=\"0\"/>",
		L"<w:overflowPunct w:val=\"0\"/>", L"<w:topLinePunct/>", L"<w:autoSpaceDE w:val=\"0\"/>",
		L"<w:autoSpaceDN w:val=\"0\"/>", L"<w:adjustRightInd w:val=\"0\"/>", L"<w:mirrorIndents/>",
		L"<w:suppressOverlap/>", L"<w:textDirection w:val=\"tbRl\"/>", L"<w:textAlignment w:val=\"center\"/>",
		L"<w:textboxTightWrap w:val=\"allLines\"/>", L"<w:divId w:val=\"12345\"/>"});
}

TEST(KeptXml, SectionProperties)
{
	CheckChildren<OOX::Logic::CSectionProperty>(L"sectPr", {
		L"<w:paperSrc w:first=\"1\" w:other=\"2\"/>", L"<w:formProt w:val=\"0\"/>", L"<w:vAlign w:val=\"center\"/>",
		L"<w:noEndnote/>", L"<w:textDirection w:val=\"tbRl\"/>"});
}

TEST(KeptXml, TableRowProperties)
{
	CheckChildren<OOX::Logic::CTableRowProperties>(L"trPr", {L"<w:hidden/>", L"<w:divId w:val=\"12345\"/>"});
	EXPECT_EQ(BinDocxRW::KeptXml::GetInnerXml(L"<w:trPr><w:hidden/></w:trPr>"), L"<w:hidden/>");
}

TEST(KeptXml, KnownPropertiesAreNotKept)
{
	EXPECT_TRUE(GetItems(Parse<OOX::Logic::CRunProperty>(L"<w:rPr><w:b/><w:u w:val=\"single\"/><w:sz w:val=\"21\"/></w:rPr>")).empty());
}

TEST(KeptXml, UnderlineColor)
{
	const OOX::Logic::CRunProperty source = Parse<OOX::Logic::CRunProperty>(
		L"<w:rPr><w:u w:val=\"wave\" w:color=\"FF0000\" w:themeColor=\"accent1\"/></w:rPr>");
	const std::vector<std::wstring> items = GetItems(source);
	ASSERT_EQ(items.size(), 1u);

	// The kind comes from its own field and may have been changed in the editor
	OOX::Logic::CRunProperty edited = Parse<OOX::Logic::CRunProperty>(L"<w:rPr><w:u w:val=\"double\"/></w:rPr>");
	BinDocxRW::KeptXml::Read(edited, items[0]);
	EXPECT_EQ(edited.m_oU->m_oVal->GetValue(), SimpleTypes::underlineDouble);
	EXPECT_NE(edited.toXML().find(L"w:color=\"ff0000\""), std::wstring::npos);
	EXPECT_TRUE(edited.m_oU->m_oThemeColor.IsInit());

	// The underline was removed
	OOX::Logic::CRunProperty removed;
	BinDocxRW::KeptXml::Read(removed, items[0]);
	EXPECT_FALSE(removed.m_oU.IsInit());
}

TEST(KeptXml, BrokenXmlIsIgnored)
{
	OOX::Logic::CRunProperty pr;
	BinDocxRW::KeptXml::Read(pr, L"");
	BinDocxRW::KeptXml::Read(pr, L"<w:rPr><w:em");
	EXPECT_TRUE(GetItems(pr).empty());
}
