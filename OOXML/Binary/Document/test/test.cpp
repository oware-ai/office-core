/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */

#include "../../../XlsxFormat/Comments/KeptNote.h"
#include "gtest/gtest.h"

#include "../BinWriter/KeptXml.h"
#include "../BinWriter/KeptSettings.h"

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

// Settings, their relationships and descriptions of fonts
class KeptSettings : public ::testing::Test
{
protected:
	std::wstring directory;

	void SetUp() override
	{
		directory = NSDirectory::CreateDirectoryWithUniqueName(NSFile::CFileBinary::GetTempPath());
		NSDirectory::CreateDirectory(directory + L"/_rels");
	}
	void TearDown() override
	{
		NSDirectory::DeleteDirectory(directory);
	}
	std::wstring GetPath() const
	{
		return directory + L"/settings.xml";
	}
	void Save(const std::wstring& name, const std::wstring& xml) const
	{
		NSFile::CFileBinary::SaveToFile(directory + L"/" + name, xml);
	}
	std::wstring Read(const std::wstring& name) const
	{
		std::wstring result;
		NSFile::CFileBinary::ReadAllTextUtf8(directory + L"/" + name, result);
		return result;
	}
	static std::wstring GetSettings(const std::wstring& content)
	{
		return L"<w:settings" + BinDocxRW::KeptSettings::GetNamespaces() + L">" + content + L"</w:settings>";
	}
	static std::wstring GetContent(const std::wstring& xml)
	{
		std::wstring result;
		for (const auto& element : BinDocxRW::KeptSettings::GetChildren(xml))
			result += element.second;
		return result;
	}
};

// What the editor writes for them is only for files without them
TEST_F(KeptSettings, ShapeDefaults)
{
	const std::wstring header = L"<w:hdrShapeDefaults><o:shapedefaults v:ext=\"edit\" spidmax=\"2052\"/></w:hdrShapeDefaults>";
	const std::wstring body   = L"<w:shapeDefaults><o:shapedefaults v:ext=\"edit\" spidmax=\"184321\" fillcolor=\"yellow\"><v:fill color=\"yellow\"/></o:shapedefaults></w:shapeDefaults>";
	const std::wstring editor = L"<w:shapeDefaults><o:shapedefaults v:ext=\"edit\" spidmax=\"1026\"/></w:shapeDefaults><w:decimalSymbol w:val=\".\"/>";

	Save(L"settings.xml", GetSettings(header + body + L"<w:decimalSymbol w:val=\",\"/>"));
	EXPECT_EQ(GetContent(BinDocxRW::KeptSettings::MergeSettings(GetSettings(editor), BinDocxRW::KeptSettings::Collect(GetPath()))),
		header + body + L"<w:decimalSymbol w:val=\".\"/>");

	Save(L"settings.xml", GetSettings(L"<w:decimalSymbol w:val=\",\"/>"));
	EXPECT_EQ(GetContent(BinDocxRW::KeptSettings::MergeSettings(GetSettings(editor), BinDocxRW::KeptSettings::Collect(GetPath()))), editor);
}

TEST_F(KeptSettings, MergedInOrder)
{
	Save(L"settings.xml", GetSettings(
		L"<w:zoom w:percent=\"120\"/><w:removePersonalInformation/><w:defaultTabStop w:val=\"708\"/><w:updateFields w:val=\"true\"/>"
		L"<w:docVars><w:docVar w:name=\"a &amp; b\" w:val=\"&lt;1&gt; &quot;x&quot;\"/></w:docVars><w:themeFontLang w:val=\"da-DK\"/>"
		L"<w:decimalSymbol w:val=\",\"/><w14:docId w14:val=\"24062061\"/><w15:chartTrackingRefBased/>"));
	const std::wstring kept = BinDocxRW::KeptSettings::Collect(GetPath());

	EXPECT_EQ(GetContent(BinDocxRW::KeptSettings::MergeSettings(GetSettings(
		L"<w:zoom w:percent=\"100\"/><w:displayBackgroundShape/><w:trackRevisions/><w:defaultTabStop w:val=\"500\"/>"
		L"<w:characterSpacingControl w:val=\"doNotCompress\"/><w:themeFontLang w:val=\"en-US\" w:eastAsia=\"zh-CN\"/><w:decimalSymbol w:val=\".\"/>"), kept)),
		L"<w:zoom w:percent=\"120\"/><w:removePersonalInformation/><w:displayBackgroundShape/><w:trackRevisions/><w:defaultTabStop w:val=\"500\"/>"
		L"<w:updateFields w:val=\"true\"/><w:docVars><w:docVar w:name=\"a &amp; b\" w:val=\"&lt;1&gt; &quot;x&quot;\"/></w:docVars>"
		L"<w:themeFontLang w:val=\"da-DK\"/><w:decimalSymbol w:val=\".\"/><w14:docId w14:val=\"24062061\"/><w15:chartTrackingRefBased/>");
}

TEST_F(KeptSettings, LatentStyles)
{
	const std::wstring latent = L"<w:latentStyles w:defQFormat=\"0\" w:count=\"376\"><w:lsdException w:name=\"Smart Link\" w:semiHidden=\"1\"/></w:latentStyles>";
	const std::wstring start  = L"<w:styles" + BinDocxRW::KeptSettings::GetNamespaces() + L"><w:docDefaults/>";
	const std::wstring end    = L"<w:style w:type=\"paragraph\" w:styleId=\"a\"/></w:styles>";
	Save(L"settings.xml", GetSettings(L"<w:zoom w:percent=\"120\"/>"));
	Save(L"styles.xml", start + latent + end);
	EXPECT_EQ(BinDocxRW::KeptSettings::GetLatentStyles(BinDocxRW::KeptSettings::Collect(GetPath()), L"default"), latent);

	Save(L"styles.xml", start + end);
	EXPECT_EQ(BinDocxRW::KeptSettings::GetLatentStyles(BinDocxRW::KeptSettings::Collect(GetPath()), L"default"), L"");
	EXPECT_EQ(BinDocxRW::KeptSettings::GetLatentStyles(L"", L"default"), L"default");
}

TEST_F(KeptSettings, NewDocumentKeepsDefaults)
{
	const std::wstring settings = GetSettings(L"<w:zoom w:percent=\"100\"/>");
	EXPECT_EQ(BinDocxRW::KeptSettings::MergeSettings(settings, L""), settings);
	EXPECT_TRUE(BinDocxRW::KeptSettings::WriteRels(GetPath(), L"", L"").empty());
	EXPECT_TRUE(BinDocxRW::KeptSettings::GetFonts(L"").empty());
}

TEST_F(KeptSettings, Relationships)
{
	Save(L"settings.xml", GetSettings(
		L"<w:attachedTemplate r:id=\"rId1\"/><w:mailMerge><w:mainDocumentType w:val=\"formLetters\"/><w:dataSource r:id=\"rId2\"/>"
		L"<w:odso><w:recipientData r:id=\"rId3\"/></w:odso></w:mailMerge><w:saveThroughXslt r:id=\"rId9\"/>"));
	const std::wstring type = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/";
	Save(L"_rels/settings.xml.rels", L"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
		L"<Relationship Id=\"rId1\" Type=\"" + type + L"attachedTemplate\" Target=\"https://example.com/a?b=1&amp;c=2\" TargetMode=\"External\"/>"
		L"<Relationship Id=\"rId2\" Type=\"" + type + L"mailMergeSource\" Target=\"file:///C:\\data\\list.xlsx\" TargetMode=\"External\"/>"
		L"<Relationship Id=\"rId3\" Type=\"" + type + L"recipientData\" Target=\"recipientData.xml\"/></Relationships>");
	const std::wstring recipients = L"<w:recipients" + BinDocxRW::KeptSettings::GetNamespaces() + L"><w:recipientData><w:active w:val=\"0\"/></w:recipientData></w:recipients>";
	Save(L"recipientData.xml", recipients);

	const std::wstring kept = BinDocxRW::KeptSettings::Collect(GetPath());
	const std::wstring content = GetContent(BinDocxRW::KeptSettings::MergeSettings(GetSettings(L""), kept));
	EXPECT_NE(content.find(L"<w:attachedTemplate r:id=\"rId1\"/>"), std::wstring::npos);
	EXPECT_NE(content.find(L"<w:recipientData r:id=\"rId3\"/>"), std::wstring::npos);
	EXPECT_EQ(content.find(L"saveThroughXslt"), std::wstring::npos) << "Its relationship is missing";

	NSDirectory::DeleteDirectory(directory + L"/_rels");
	const std::vector<std::wstring> parts = BinDocxRW::KeptSettings::WriteRels(GetPath(), kept, L"");
	ASSERT_EQ(parts.size(), 1u);
	EXPECT_EQ(Read(parts[0]), recipients);
	const std::wstring rels = Read(L"_rels/settings.xml.rels");
	EXPECT_NE(rels.find(L"Target=\"https://example.com/a?b=1&amp;c=2\" TargetMode=\"External\""), std::wstring::npos);
	EXPECT_NE(rels.find(L"Target=\"file:///C:\\data\\list.xlsx\" TargetMode=\"External\""), std::wstring::npos);
	EXPECT_NE(rels.find(L"Target=\"" + parts[0] + L"\"/>"), std::wstring::npos);
}

TEST_F(KeptSettings, EmbeddedFonts)
{
	Save(L"settings.xml", GetSettings(L""));
	Save(L"fontTable.xml", L"<w:fonts" + BinDocxRW::KeptSettings::GetNamespaces() + L"><w:font w:name=\"A\"><w:embedRegular r:id=\"rId1\" w:fontKey=\"{0}\"/>"
		L"<w:embedBold r:id=\"rId2\"/><w:embedItalic r:id=\"rId3\"></w:embedItalic><w:embedBoldItalic r:id=\"rId4\"/></w:font>"
		L"<w:font w:name=\"B\"><w:embedRegular r:id=\"rId1\"/></w:font></w:fonts>");
	const std::wstring rel = L"\" Type=\"" + std::wstring(KeptFonts::c_sRelationType) + L"\" Target=\"";
	Save(L"_rels/fontTable.xml.rels", L"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
		L"<Relationship Id=\"rId1" + rel + L"fonts/font1.odttf\"/><Relationship Id=\"rId2" + rel + L"fonts/missing.odttf\"/>"
		L"<Relationship Id=\"rId3" + rel + L"../settings.xml\"/><Relationship Id=\"rId4" + rel + L"settings.xml\"/></Relationships>");
	NSDirectory::CreateDirectory(directory + L"/fonts");
	NSDirectory::CreateDirectory(directory + L"/media");
	NSDirectory::CreateDirectory(directory + L"/saved");
	Save(L"fonts/font1.odttf", L"font data");

	const std::wstring media = directory + L"/media";
	const std::wstring kept  = BinDocxRW::KeptSettings::Collect(GetPath(), media);
	EXPECT_EQ(Read(L"media/embeddedfont1.odttf"), L"font data");
	EXPECT_FALSE(NSFile::CFileBinary::Exists(media + L"/embeddedfont2.odttf")) << "One file for both fonts";

	auto fonts = BinDocxRW::KeptSettings::GetFonts(kept);
	BinDocxRW::KeptSettings::RestoreEmbeddedFonts(fonts, media, directory + L"/saved");
	ASSERT_EQ(fonts.size(), 2u);
	EXPECT_EQ(fonts[0].second, L"<w:font w:name=\"A\"><w:embedRegular r:id=\"rId1\" w:fontKey=\"{0}\"/></w:font>") << "The others have no font file";
	EXPECT_EQ(fonts[1].second, L"<w:font w:name=\"B\"><w:embedRegular r:id=\"rId1\"/></w:font>");
	EXPECT_EQ(Read(L"saved/fonts/font1.odttf"), L"font data");
	EXPECT_NE(Read(L"saved/_rels/fontTable.xml.rels").find(L"Id=\"rId1" + rel + L"fonts/font1.odttf\"/>"), std::wstring::npos);

	for (const wchar_t* name : {L"../settings.xml", L"embeddedfont.odttf", L"embeddedfont1.xml", L"embeddedfont1/../2.odttf", L"/embeddedfont1.odttf", L"embeddedfont1.odttf/x"})
		EXPECT_FALSE(KeptFonts::IsFileName(name));
}

TEST_F(KeptSettings, Fonts)
{
	Save(L"settings.xml", GetSettings(L""));
	Save(L"fontTable.xml", L"<w:fonts" + BinDocxRW::KeptSettings::GetNamespaces() + L"><w:font w:name=\"A &amp; B\"><w:altName w:val=\"C\"/>"
		L"<w:pitch w:val=\"variable\"/><w:embedRegular r:id=\"rId1\" w:fontKey=\"{0}\"/></w:font></w:fonts>");
	const auto fonts = BinDocxRW::KeptSettings::GetFonts(BinDocxRW::KeptSettings::Collect(GetPath()));
	ASSERT_EQ(fonts.size(), 1u);
	EXPECT_EQ(fonts[0].first, L"A & B");
	EXPECT_EQ(fonts[0].second, L"<w:font w:name=\"A &amp; B\"><w:altName w:val=\"C\"/><w:pitch w:val=\"variable\"/></w:font>");
}

TEST(KeptNote, ShapeGetsNewIdAndPlace)
{
	using namespace OOX::Spreadsheet;
	const std::wstring xml = L"<v:shape id=\"note\" o:spid=\"_x0000_s1025\" type=\"#own\" style='position:absolute; margin-left:59.25pt;width:96pt;visibility:visible' "
		L"fillcolor=\"red\"><v:fill type=\"frame\"/><x:ClientData ObjectType=\"Note\"><x:Anchor>\r\n 1, 15, 0, 10, 3, 15, 4, 4</x:Anchor>"
		L"<x:Row>1</x:Row><x:Column>0</x:Column><x:Visible/></x:ClientData></v:shape>";

	const std::wstring same = KeptNote::PrepareShape(xml, L"s1", L"1,15,0,10,3,15,4,4", L"margin-left:1pt;", 7, 2);
	EXPECT_EQ(same, L"<v:shape id=\"s1\"  type=\"#_x0000_t202\" style='position:absolute; margin-left:59.25pt;width:96pt;visibility:visible' "
		L"fillcolor=\"red\"><v:fill type=\"frame\"/><x:ClientData ObjectType=\"Note\"><x:Anchor>\r\n 1, 15, 0, 10, 3, 15, 4, 4</x:Anchor>"
		L"<x:Row>7</x:Row><x:Column>2</x:Column><x:Visible/></x:ClientData></v:shape>");

	std::wstring entity = xml;
	KeptNote::ReplaceBetween(entity, L"<x:Anchor>", L"</x:Anchor>", L"&#13;&#xA;  1, 15, 0, 10, 3, 15, 4, 4");
	EXPECT_NE(KeptNote::PrepareShape(entity, L"s1", L"1,15,0,10,3,15,4,4", L"margin-left:1pt;", 7, 2).find(L"margin-left:59.25pt"), std::wstring::npos);

	const std::wstring moved = KeptNote::PrepareShape(xml, L"s1", L"2,15,0,10,4,15,4,4", L"margin-left:1pt;width:2pt;", 7, 2);
	EXPECT_NE(moved.find(L"style='position:absolute;visibility:visible;margin-left:1pt;width:2pt;'"), std::wstring::npos) << std::string(moved.begin(), moved.end());
	EXPECT_NE(moved.find(L"<x:Anchor>2,15,0,10,4,15,4,4</x:Anchor>"), std::wstring::npos);
}
