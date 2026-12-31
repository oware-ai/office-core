// SPDX-FileCopyrightText: 2026 Euro-Office contributors
// SPDX-License-Identifier: AGPL-3.0-only

// What old files know about the document: the properties of the user, and the titles of the slides

#include "gtest/gtest.h"

#include "../../../DesktopEditor/common/File.h"
#include "../../Common/SummaryInformation/CodePageOle.h"
#include "../../Common/SummaryInformation/CustomProperties.h"
#include "../../Common/SummaryInformation/Property.h"
#include "../../XlsFile/Format/Binary/CFStream.h"
#include "../PPTXWriter/TitleCase.h"

namespace
{
	typedef std::vector<BYTE> Bytes;

	template<class T> void Add(Bytes& data, T value)
	{
		const BYTE* bytes = (const BYTE*)&value;
		data.insert(data.end(), bytes, bytes + sizeof(T));
	}
	template<class T> Bytes GetValue(unsigned short type, T value)
	{
		Bytes result;
		Add<_UINT32>(result, type);
		Add(result, value);
		return result;
	}
	Bytes GetText(unsigned short type, const std::string& text)
	{
		Bytes result = GetValue<_UINT32>(type, (_UINT32)text.size());
		result.insert(result.end(), text.begin(), text.end());
		return result;
	}
	// The set after some other data
	Bytes GetSet(const std::vector<std::pair<_UINT32, Bytes>>& properties)
	{
		Bytes result(12, 0xCC), values;
		const size_t header = 8 + 8 * properties.size();
		Bytes offsets;
		for (const auto& property : properties)
		{
			Add<_UINT32>(offsets, property.first);
			Add<_UINT32>(offsets, (_UINT32)(header + values.size()));
			values.insert(values.end(), property.second.begin(), property.second.end());
			values.resize((values.size() + 3) / 4 * 4);
		}
		Add<_UINT32>(result, (_UINT32)(header + values.size()));
		Add<_UINT32>(result, (_UINT32)properties.size());
		result.insert(result.end(), offsets.begin(), offsets.end());
		result.insert(result.end(), values.begin(), values.end());
		return result;
	}
	Bytes GetNames(const std::vector<std::pair<_UINT32, std::string>>& names, bool utf16)
	{
		Bytes result;
		Add<_UINT32>(result, (_UINT32)names.size());
		for (const auto& name : names)
		{
			Add<_UINT32>(result, name.first);
			Add<_UINT32>(result, (_UINT32)name.second.size() + 1);
			for (size_t i = 0; i <= name.second.size(); ++i)
			{
				const unsigned char c = i < name.second.size() ? name.second[i] : 0;
				if (utf16)
					Add<unsigned short>(result, c);
				else
					result.push_back(c);
			}
			if (utf16)
				result.resize((result.size() + 3) / 4 * 4);
		}
		return result;
	}
	bool Has(const std::wstring& text, const std::wstring& part) { return std::wstring::npos != text.find(part); }
}

TEST(CustomProperties, all_types_and_a_link)
{
	OLEPS::CCustomProperties properties;
	const Bytes data = GetSet({
		{0, GetNames({{2, "Client & co"}, {3, "Number"}, {4, "Ratio"}, {5, "Checked"}, {6, "Date"}, {7, "_PID_LINKBASE"}, {8, "_PID_HLINKS"}}, false)},
		{1, GetValue<_UINT32>(2, 1252)},
		{2, GetText(0x1E, std::string("K\xF8" "benhavn <1>\0", 14))},
		{0x01000002, GetText(0x1E, std::string("mark\0", 5))},
		{3, GetValue<_INT32>(3, -7)},
		{4, GetValue<double>(5, 0.1)},
		{5, GetValue<_UINT32>(0x0B, 0xFFFF)},
		{6, GetValue<_UINT64>(0x40, 125911584000000000ULL + 330000000ULL)},
		{7, GetText(0x41, std::string("h\0:\0\0\0", 6))},
		{8, GetText(0x41, "links")}});
	properties.Read(data, 12);
	const std::wstring xml = properties.GetXml();
	EXPECT_TRUE(Has(xml, L"pid=\"2\" name=\"Client &amp; co\" linkTarget=\"mark\"><vt:lpwstr>K\u00F8benhavn &lt;1&gt;</vt:lpwstr>")) << std::string(xml.begin(), xml.end());
	EXPECT_TRUE(Has(xml, L"pid=\"3\" name=\"Number\"><vt:i4>-7</vt:i4>"));
	EXPECT_TRUE(Has(xml, L"name=\"Ratio\"><vt:r8>0.1</vt:r8>"));
	EXPECT_TRUE(Has(xml, L"name=\"Checked\"><vt:bool>true</vt:bool>"));
	EXPECT_TRUE(Has(xml, L"pid=\"6\" name=\"Date\"><vt:filetime>2000-01-01T00:00:33Z</vt:filetime>")) << std::string(xml.begin(), xml.end());
	EXPECT_FALSE(Has(xml, L"_PID"));
	EXPECT_EQ(L"h:", properties.GetHyperlinkBase());
}

TEST(CustomProperties, unicode_names)
{
	OLEPS::CCustomProperties properties;
	properties.Read(GetSet({{0, GetNames({{2, "One"}, {3, "Four"}}, true)}, {1, GetValue<_UINT32>(2, 1200)},
		{2, GetText(0x1E, std::string("a\0b\0\0\0", 6))}, {3, GetValue<_INT32>(3, 4)}}), 12);
	EXPECT_TRUE(Has(properties.GetXml(), L"name=\"One\"><vt:lpwstr>ab</vt:lpwstr>"));
	EXPECT_TRUE(Has(properties.GetXml(), L"name=\"Four\"><vt:i4>4</vt:i4>"));
}

TEST(CustomProperties, damaged_data)
{
	const Bytes data = GetSet({{0, GetNames({{2, "One"}, {3, "Two"}}, false)}, {1, GetValue<_UINT32>(2, 1252)}, {2, GetText(0x1E, "text")}, {3, GetValue<_INT32>(3, 4)}});
	for (size_t size = 0; size < data.size(); ++size)
	{
		OLEPS::CCustomProperties properties;
		properties.Read(Bytes(data.begin(), data.begin() + size), 12);
		EXPECT_FALSE(Has(properties.GetXml(), L"name=\"Two\""));
	}
	OLEPS::CCustomProperties properties;
	properties.Read(data, 1000);
	EXPECT_TRUE(properties.GetXml().empty());
}

// The length of wide texts counts characters, the one of other texts bytes. A length that goes past the file is wrong.
TEST(PropertyTexts, lengths)
{
	Bytes data;
	Add<_INT32>(data, 5);
	for (const wchar_t c : { L'K', L'\u00F8', L'b', L'e', L'\0', L'\0' }) // the last one fills up to four bytes
		Add<_UINT16>(data, (_UINT16)c);
	Add<_INT32>(data, 3);
	for (const char c : { 'a', 'b', '\0' })
		Add<char>(data, c);
	Add<_INT32>(data, 0x7FFFFFFF);

	const std::wstring file = NSFile::CFileBinary::CreateTempFileWithUniqueName(NSFile::CFileBinary::GetTempPath(), L"PRP");
	{
		POLE::Storage storage(file.c_str());
		ASSERT_TRUE(storage.open(true, true));
		POLE::Stream stream(&storage, L"texts", true, data.size());
		stream.write(data.data(), data.size());
		stream.flush();
	}
	{
		POLE::Storage storage(file.c_str());
		ASSERT_TRUE(storage.open());
		XLS::CFStreamPtr stream(new XLS::CFStream(new POLE::Stream(&storage, L"texts")));

		OLEPS::PropertyWString wide(1, OLEPS::Property::VT_LPWSTR);
		EXPECT_TRUE(wide.Read(stream));
		EXPECT_EQ(L"K\u00F8be", wide.toString());

		OLEPS::PropertyString narrow(1, OLEPS::Property::VT_LPSTR, 1252);
		EXPECT_TRUE(narrow.Read(stream));
		EXPECT_EQ(L"ab", narrow.toString());

		OLEPS::PropertyWString tooLong(1, OLEPS::Property::VT_LPWSTR);
		EXPECT_FALSE(tooLong.Read(stream));
		EXPECT_EQ(L"", tooLong.toString());
	}
	NSFile::CFileBinary::Remove(file);
}

TEST(TitleCase, only_titles_in_capitals)
{
	std::wstring first = L"\u00C5RETS ", second = L"PLAN\v2\r";
	EXPECT_TRUE(PPT::CTitleCase::Restore({&first, &second}, L"\u00C5rets Plan 2"));
	EXPECT_EQ(L"\u00C5rets ", first);
	EXPECT_EQ(L"Plan\v2\r", second);

	std::wstring text = L"PLAN";
	EXPECT_FALSE(PPT::CTitleCase::Restore({&text}, L"PLAN"));
	EXPECT_FALSE(PPT::CTitleCase::Restore({&text}, L"Plans"));
	EXPECT_FALSE(PPT::CTitleCase::Restore({&text}, L"Clan"));
	EXPECT_EQ(L"PLAN", text);
	text = L"PlAN";
	EXPECT_FALSE(PPT::CTitleCase::Restore({&text}, L"Plan"));
}
