/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <functional>
#include <map>
#include <string>

#include "../../DesktopEditor/common/File.h"
#include "../../DesktopEditor/common/Directory.h"
#include "../../DesktopEditor/xml/include/xmlutils.h"

// Embedded font files. The editor doesn't use them: they wait in the media folder of the document, like the data
// of OLE objects. In the XML that goes through the editor r:id is the name of that file instead of a relationship.
namespace KeptFonts
{
	const wchar_t* const c_sRelationType = L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/font";
	const wchar_t* const c_sFileName     = L"embeddedfont";

	// Calls getId for each r:id. Elements that get an empty one are removed
	inline std::wstring ReplaceIds(std::wstring xml, const std::function<std::wstring(const std::wstring&)>& getId)
	{
		const std::wstring attribute = L" r:id=\"";
		size_t pos = 0;
		while (std::wstring::npos != (pos = xml.find(attribute, pos)))
		{
			const size_t valueStart = pos + attribute.length();
			const size_t valueEnd   = xml.find(L'"', valueStart);
			const size_t start      = xml.rfind(L'<', pos);
			size_t end              = xml.find(L'>', valueStart);
			if (std::wstring::npos == valueEnd || std::wstring::npos == start || std::wstring::npos == end)
				return L"";

			const std::wstring id = getId(xml.substr(valueStart, valueEnd - valueStart));
			if (!id.empty())
			{
				xml.replace(valueStart, valueEnd - valueStart, id);
				pos = valueStart + id.length();
				continue;
			}
			if (L'/' != xml[end - 1])
				end = xml.find(L'>', end + 1);
			if (std::wstring::npos == end)
				return L"";
			xml.erase(start, end + 1 - start);
			pos = start;
		}
		return xml;
	}
	// The name comes back from the editor, so it can be anything
	inline bool IsFileName(const std::wstring& name)
	{
		const std::wstring start = c_sFileName;
		const size_t dot = name.find(L'.');
		if (std::wstring::npos == dot || dot <= start.length() || 0 != name.compare(0, start.length(), start)
			|| std::wstring::npos != name.substr(0, dot).find_first_not_of(L"0123456789", start.length()))
			return false;

		const std::wstring extension = name.substr(dot + 1);
		return L"odttf" == extension || L"fntdata" == extension || L"ttf" == extension;
	}
	inline std::map<std::wstring, std::wstring> GetTargets(const std::wstring& partPath)
	{
		std::map<std::wstring, std::wstring> targets;
		const std::wstring separator = FILE_SEPARATOR_STR;
		const std::wstring relsPath  = NSFile::GetDirectoryName(partPath) + separator + L"_rels" + separator + NSFile::GetFileName(partPath) + L".rels";

		XmlUtils::CXmlLiteReader reader;
		if (!NSFile::CFileBinary::Exists(relsPath) || !reader.FromFile(relsPath) || !reader.ReadNextNode() || reader.IsEmptyNode())
			return targets;

		const int depth = reader.GetDepth();
		while (reader.ReadNextSiblingNode(depth))
		{
			std::wstring id, target;
			bool isExternal = false;
			for (bool next = reader.MoveToFirstAttribute(); next; next = reader.MoveToNextAttribute())
			{
				const std::wstring name = reader.GetName();
				if (L"Id" == name)
					id = reader.GetText();
				else if (L"Target" == name)
					target = reader.GetText();
				else if (L"TargetMode" == name)
					isExternal = L"External" == reader.GetText();
			}
			reader.MoveToElement();
			// Only files below the folder of the part
			if (!isExternal && !target.empty() && L'/' != target[0] && std::wstring::npos == target.find(L"..")
				&& std::wstring::npos == target.find_first_of(L"\\:"))
				targets[id] = target;
		}
		return targets;
	}

	// partPath: the part of the opened file that the XML is from
	inline std::wstring Store(const std::wstring& xml, const std::wstring& partPath, const std::wstring& mediaDirectory)
	{
		std::map<std::wstring, std::wstring> targets, names;
		if (!mediaDirectory.empty() && std::wstring::npos != xml.find(L" r:id=\""))
			targets = GetTargets(partPath);

		return ReplaceIds(xml, [&](const std::wstring& id) -> std::wstring
		{
			if (names.count(id))
				return names[id];

			const auto target = targets.find(id);
			if (targets.end() == target)
				return L"";

			const std::wstring source = NSFile::GetDirectoryName(partPath) + FILE_SEPARATOR_STR + target->second;
			const std::wstring extension = XmlUtils::GetLower(NSFile::GetFileExtention(source));
			std::wstring name, path;
			int index = 0;
			do
			{
				name = c_sFileName + std::to_wstring(++index) + L"." + extension;
				path = mediaDirectory + FILE_SEPARATOR_STR + name;
			}
			while (NSFile::CFileBinary::Exists(path));

			if (!IsFileName(name) || !NSFile::CFileBinary::Exists(source) || !NSFile::CFileBinary::Copy(source, path))
				return L"";
			return names[id] = name;
		});
	}
	// Puts the files into the saved document
	class CRestorer
	{
	public:
		// addRelationship gets the target and returns the id
		CRestorer(const std::wstring& mediaDirectory, const std::wstring& partDirectory, const std::function<std::wstring(const std::wstring&)>& addRelationship)
			: m_mediaDirectory(mediaDirectory), m_partDirectory(partDirectory), m_addRelationship(addRelationship)
		{
		}
		std::wstring Restore(const std::wstring& xml)
		{
			return ReplaceIds(xml, [this](const std::wstring& name) { return GetId(name); });
		}
	private:
		std::wstring m_mediaDirectory;
		std::wstring m_partDirectory;
		std::function<std::wstring(const std::wstring&)> m_addRelationship;
		std::map<std::wstring, std::wstring> m_ids;

		std::wstring GetId(const std::wstring& name)
		{
			const auto id = m_ids.find(name);
			if (m_ids.end() != id)
				return id->second;

			const std::wstring source = m_mediaDirectory + FILE_SEPARATOR_STR + name;
			if (!IsFileName(name) || !NSFile::CFileBinary::Exists(source))
				return L"";

			const std::wstring directory = m_partDirectory + FILE_SEPARATOR_STR + L"fonts";
			const std::wstring fileName  = L"font" + std::to_wstring(m_ids.size() + 1) + L"." + NSFile::GetFileExtention(name);
			NSDirectory::CreateDirectories(directory);
			if (!NSFile::CFileBinary::Copy(source, directory + FILE_SEPARATOR_STR + fileName))
				return L"";
			return m_ids[name] = m_addRelationship(L"fonts/" + fileName);
		}
	};
}
