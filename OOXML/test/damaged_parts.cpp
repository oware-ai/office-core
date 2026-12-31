/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
// The editor learns which parts of a document could not be read: their names wait in the media folder.

#include "common.h"

#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/common/File.h"
#include "../../OfficeUtils/src/OfficeUtils.h"

#include <gtest/gtest.h>

#include <functional>
#include <string>

namespace
{
	const std::wstring SEP = FILE_SEPARATOR_STR;

	std::wstring Example(const std::wstring& folder, const std::wstring& file)
	{
		return L"ExampleFiles" + SEP + folder + SEP + file;
	}
	size_t Number(const std::string& bytes, size_t pos, int count)
	{
		size_t result = 0;
		for (int i = count - 1; i >= 0; --i)
			result = result << 8 | static_cast<unsigned char>(bytes[pos + i]);
		return result;
	}
	// The package with other bytes in the middle of the packed part, like a file from a broken disk
	std::wstring Break(const std::wstring& source, const std::string& part)
	{
		std::string bytes = ReadFileBytes(source);
		for (size_t pos = bytes.find("PK\x01\x02"); std::string::npos != pos; pos = bytes.find("PK\x01\x02", pos + 4))
		{
			if (0 != bytes.compare(pos + 46, Number(bytes, pos + 28, 2), part))
				continue;
			const size_t header = Number(bytes, pos + 42, 4);
			const size_t start  = header + 30 + Number(bytes, header + 26, 2) + Number(bytes, header + 28, 2);
			const size_t middle = start + Number(bytes, pos + 20, 4) / 2;
			for (size_t i = middle; i < middle + 4; ++i)
				bytes[i] ^= 0x5A;
			const std::wstring result = GetWorkDir() + SEP + L"broken" + source.substr(source.rfind(L'.'));
			NSFile::CFileBinary file;
			file.CreateFileW(result);
			file.WriteFile(reinterpret_cast<const BYTE*>(bytes.data()), static_cast<DWORD>(bytes.size()));
			file.CloseFile();
			return result;
		}
		ADD_FAILURE() << "no part " << part;
		return source;
	}
	// The package after a change to its unpacked files
	std::wstring Change(const std::wstring& source, const std::function<void(const std::wstring&)>& change)
	{
		const std::wstring dir = GetWorkDir();
		std::string error;
		EXPECT_TRUE(Unpack(source, dir, error)) << error;
		change(dir + SEP);
		const std::wstring result = GetWorkDir() + SEP + L"changed" + source.substr(source.rfind(L'.'));
		COfficeUtils utils(NULL);
		EXPECT_EQ(S_OK, utils.CompressFileOrDirectory(dir, result));
		return result;
	}
	// What the editor is told. The document must open anyway, and what is saved must not have the list in it
	std::string Damaged(const std::wstring& file)
	{
		const std::wstring dir = GetWorkDir() + SEP;
		const std::wstring extension = file.substr(file.rfind(L'.'));
		std::string error;
		EXPECT_TRUE(ConvertTo(file, dir + L"Editor.bin", dir, error)) << error;
		const std::string result = ReadFileBytes(dir + L"media" + SEP + L"damagedparts.xml");

		const std::wstring saved = GetWorkDir();
		EXPECT_TRUE(ConvertTo(dir + L"Editor.bin", dir + L"saved" + extension, GetWorkDir(), error)) << error;
		EXPECT_TRUE(Unpack(dir + L"saved" + extension, saved, error)) << error;
		for (const std::wstring& name : NSDirectory::GetFiles(saved, true))
			EXPECT_EQ(std::wstring::npos, name.find(L"damagedparts"));
		return result;
	}
	const std::wstring DOCX = Example(L"docx2bin", L"kept_package.docx");
}

TEST(DamagedParts, NothingIsSaidOfAGoodFile)
{
	EXPECT_EQ("", Damaged(DOCX));
}
TEST(DamagedParts, PartThatCannotBeUnpacked)
{
	const std::string damaged = Damaged(Break(DOCX, "word/document.xml"));
	EXPECT_NE(std::string::npos, damaged.find("<part name=\"/word/document.xml\"/>")) << damaged;
	EXPECT_EQ(1u, Count(damaged, "<part ")) << damaged;
}
TEST(DamagedParts, PartThatIsCutOff)
{
	const std::string damaged = Damaged(Change(DOCX, [](const std::wstring& dir)
	{
		const std::wstring name = dir + L"word" + SEP + L"document.xml";
		const std::string xml = ReadFileBytes(name);
		NSFile::CFileBinary file;
		file.CreateFileW(name);
		file.WriteFile(reinterpret_cast<const BYTE*>(xml.data()), static_cast<DWORD>(xml.size() * 2 / 3));
		file.CloseFile();
	}));
	EXPECT_NE(std::string::npos, damaged.find("<part name=\"/word/document.xml\"/>")) << damaged;
}
TEST(DamagedParts, PartThatIsMissing)
{
	const std::string damaged = Damaged(Change(DOCX, [](const std::wstring& dir)
	{
		EXPECT_TRUE(NSFile::CFileBinary::Remove(dir + L"word" + SEP + L"media" + SEP + L"image1.png"));
	}));
	EXPECT_NE(std::string::npos, damaged.find("<part name=\"/word/media/image1.png\"/>")) << damaged;
}
TEST(DamagedParts, PartThatIsMadeAgain)
{
	EXPECT_EQ("", Damaged(Change(DOCX, [](const std::wstring& dir)
	{
		const std::wstring name = dir + L"word" + SEP + L"_rels" + SEP + L"document.xml.rels";
		std::string xml = ReadFileBytes(name);
		const size_t end = xml.find("</Relationships>");
		ASSERT_NE(std::string::npos, end);
		xml.insert(end, "<Relationship Id=\"rIdCalc\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/calcChain\" Target=\"calcChain.xml\"/>");
		NSFile::CFileBinary file;
		file.CreateFileW(name);
		file.WriteFile(reinterpret_cast<const BYTE*>(xml.data()), static_cast<DWORD>(xml.size()));
		file.CloseFile();
	})));
}
