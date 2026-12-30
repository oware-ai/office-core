/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../../../../DesktopEditor/common/File.h"
#include "../../../../DesktopEditor/common/Directory.h"
#include "../../../../DesktopEditor/xml/include/xmlutils.h"
#include "../../KeptFonts.h"

// Settings, latent styles and descriptions of fonts that the editor doesn't use. They go through it as one piece of XML
// <w:kept><w:content><w:settings/><w:rels/><w:styles/><w:fonts/></w:content></w:kept> and are merged into what it saves.
namespace BinDocxRW
{
namespace KeptSettings
{
	using Element  = std::pair<std::wstring, std::wstring>; // name, xml
	using Elements = std::vector<Element>;

	const wchar_t* const c_sRecipientsContentType = L"application/vnd.openxmlformats-officedocument.wordprocessingml.mailMergeRecipientData+xml";

	// All children of w:settings in the order of the schema. What the file format got later follows them
	inline const std::vector<std::wstring>& GetOrder()
	{
		static const std::vector<std::wstring> order = {
			L"w:writeProtection", L"w:view", L"w:zoom", L"w:removePersonalInformation", L"w:removeDateAndTime",
			L"w:doNotDisplayPageBoundaries", L"w:displayBackgroundShape", L"w:printPostScriptOverText",
			L"w:printFractionalCharacterWidth", L"w:printFormsData", L"w:embedTrueTypeFonts", L"w:embedSystemFonts",
			L"w:saveSubsetFonts", L"w:saveFormsData", L"w:mirrorMargins", L"w:alignBordersAndEdges",
			L"w:bordersDoNotSurroundHeader", L"w:bordersDoNotSurroundFooter", L"w:gutterAtTop", L"w:hideSpellingErrors",
			L"w:hideGrammaticalErrors", L"w:activeWritingStyle", L"w:proofState", L"w:formsDesign", L"w:attachedTemplate",
			L"w:linkStyles", L"w:stylePaneFormatFilter", L"w:stylePaneSortMethod", L"w:documentType", L"w:mailMerge",
			L"w:revisionView", L"w:trackRevisions", L"w:doNotTrackMoves", L"w:doNotTrackFormatting", L"w:documentProtection",
			L"w:autoFormatOverride", L"w:styleLockTheme", L"w:styleLockQFSet", L"w:defaultTabStop", L"w:autoHyphenation",
			L"w:consecutiveHyphenLimit", L"w:hyphenationZone", L"w:doNotHyphenateCaps", L"w:showEnvelope",
			L"w:summaryLength", L"w:clickAndTypeStyle", L"w:defaultTableStyle", L"w:evenAndOddHeaders",
			L"w:bookFoldRevPrinting", L"w:bookFoldPrinting", L"w:bookFoldPrintingSheets", L"w:drawingGridHorizontalSpacing",
			L"w:drawingGridVerticalSpacing", L"w:displayHorizontalDrawingGridEvery", L"w:displayVerticalDrawingGridEvery",
			L"w:doNotUseMarginsForDrawingGridOrigin", L"w:drawingGridHorizontalOrigin", L"w:drawingGridVerticalOrigin",
			L"w:doNotShadeFormData", L"w:noPunctuationKerning", L"w:characterSpacingControl", L"w:printTwoOnOne",
			L"w:strictFirstAndLastChars", L"w:noLineBreaksAfter", L"w:noLineBreaksBefore", L"w:savePreviewPicture",
			L"w:doNotValidateAgainstSchema", L"w:saveInvalidXml", L"w:ignoreMixedContent", L"w:alwaysShowPlaceholderText",
			L"w:doNotDemarcateInvalidXml", L"w:saveXmlDataOnly", L"w:useXSLTWhenSaving", L"w:saveThroughXslt",
			L"w:showXMLTags", L"w:alwaysMergeEmptyNamespace", L"w:updateFields", L"w:hdrShapeDefaults", L"w:footnotePr",
			L"w:endnotePr", L"w:compat", L"w:docVars", L"w:rsids", L"m:mathPr", L"w:attachedSchema", L"w:themeFontLang",
			L"w:clrSchemeMapping", L"w:doNotIncludeSubdocsInStats", L"w:doNotAutoCompressPictures", L"w:forceUpgrade",
			L"w:captions", L"w:readModeInkLockDown", L"w:smartTagType", L"sl:schemaLibrary", L"w:shapeDefaults",
			L"w:doNotEmbedSmartTags", L"w:decimalSymbol", L"w:listSeparator"};
		return order;
	}
	// The editor writes these itself, or they describe what changes with each save
	inline bool IsWrittenByEditor(const std::wstring& name)
	{
		static const std::set<std::wstring> names = {
			L"w:mirrorMargins", L"w:gutterAtTop", L"w:proofState",
			L"w:trackRevisions", L"w:documentProtection", L"w:defaultTabStop", L"w:autoHyphenation",
			L"w:consecutiveHyphenLimit", L"w:hyphenationZone", L"w:doNotHyphenateCaps", L"w:evenAndOddHeaders",
			L"w:footnotePr", L"w:endnotePr", L"w:compat", L"w:rsids", L"m:mathPr", L"w:clrSchemeMapping", L"w:decimalSymbol", L"w:listSeparator"};
		return names.count(name) > 0;
	}
	// The first depends on the background of the page, which can be changed. The second is the same for all documents
	// of the editor, but in a file it says how new shapes look. Of the others it knows only a part
	inline bool IsAddedByEditor(const std::wstring& name)
	{
		return L"w:displayBackgroundShape" == name || L"w:shapeDefaults" == name || L"w:revisionView" == name || L"w:writeProtection" == name;
	}
	inline bool HasKnownPrefix(const std::wstring& name)
	{
		static const std::set<std::wstring> prefixes = {L"w", L"m", L"sl", L"w14", L"w15"};
		return prefixes.count(name.substr(0, name.find(L':'))) > 0;
	}
	inline size_t GetPosition(const std::wstring& name)
	{
		const std::vector<std::wstring>& order = GetOrder();
		return std::find(order.begin(), order.end(), name) - order.begin();
	}

	inline std::wstring GetNamespaces()
	{
		return L" xmlns:o=\"urn:schemas-microsoft-com:office:office\""
			   L" xmlns:r=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships\""
			   L" xmlns:m=\"http://schemas.openxmlformats.org/officeDocument/2006/math\" xmlns:v=\"urn:schemas-microsoft-com:vml\""
			   L" xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\""
			   L" xmlns:w14=\"http://schemas.microsoft.com/office/word/2010/wordml\""
			   L" xmlns:w15=\"http://schemas.microsoft.com/office/word/2012/wordml\""
			   L" xmlns:sl=\"http://schemas.openxmlformats.org/schemaLibrary/2006/main\"";
	}
	inline Elements ReadChildren(XmlUtils::CXmlLiteReader& reader)
	{
		Elements result;
		if (reader.IsEmptyNode())
			return result;

		const int depth = reader.GetDepth();
		while (reader.ReadNextSiblingNode(depth))
		{
			const std::wstring name = reader.GetName();
			result.push_back(Element(name, reader.GetOuterXml()));
		}
		return result;
	}
	inline Elements GetChildren(const std::wstring& xml)
	{
		XmlUtils::CXmlLiteReader reader;
		return !xml.empty() && reader.FromString(xml) && reader.ReadNextNode() ? ReadChildren(reader) : Elements();
	}
	inline Elements GetFileChildren(const std::wstring& path)
	{
		XmlUtils::CXmlLiteReader reader;
		return NSFile::CFileBinary::Exists(path) && reader.FromFile(path) && reader.ReadNextNode() ? ReadChildren(reader) : Elements();
	}
	// <a><b/><c/></a> -> <b/><c/> of the child with this name
	inline Elements GetPart(const std::wstring& kept, const std::wstring& name)
	{
		std::wstring xml = kept;
		const size_t pos = xml.find_first_of(L" >/", 1);
		if (std::wstring::npos == pos)
			return Elements();
		xml.insert(pos, GetNamespaces());

		for (const Element& content : GetChildren(xml))
		{
			for (const Element& part : GetChildren(L"<w:content" + GetNamespaces() + content.second.substr(std::wstring(L"<w:content").length())))
			{
				if (name == part.first)
					return GetChildren(L"<" + name + GetNamespaces() + part.second.substr(name.length() + 1));
			}
		}
		return Elements();
	}
	inline std::wstring GetAttribute(const std::wstring& xml, const std::wstring& name)
	{
		XmlUtils::CXmlLiteReader reader;
		const size_t pos = xml.find_first_of(L" >/", 1);
		if (std::wstring::npos == pos || !reader.FromString(std::wstring(xml).insert(pos, GetNamespaces())) || !reader.ReadNextNode() || !reader.MoveToFirstAttribute())
			return L"";
		do
		{
			if (name == reader.GetName())
				return reader.GetText();
		}
		while (reader.MoveToNextAttribute());
		return L"";
	}

	// The picture that new shapes are filled with waits in the media folder of the document, like the data of OLE objects
	const wchar_t* const c_sPictureName = L"shapedefaults";

	// The name comes back from the editor, so it can be anything
	inline bool IsPictureName(const std::wstring& name)
	{
		static const std::set<std::wstring> extensions = {L"png", L"jpg", L"jpeg", L"gif", L"bmp", L"tif", L"tiff", L"wmf", L"emf", L"svg"};
		const std::wstring start = c_sPictureName;
		const size_t dot = name.find(L'.');
		return std::wstring::npos != dot && dot > start.length() && 0 == name.compare(0, start.length(), start)
			   && std::wstring::npos == name.substr(0, dot).find_first_not_of(L"0123456789", start.length()) && extensions.count(name.substr(dot + 1)) > 0;
	}
	inline bool IsPicture(const std::wstring& type)
	{
		const std::wstring name = L"/relationships/image";
		return type.length() > name.length() && 0 == type.compare(type.length() - name.length(), name.length(), name);
	}
	// Returns the name in the media folder. Empty: there is no such picture
	inline std::wstring StorePicture(const std::wstring& settingsPath, const std::wstring& id, const std::wstring& mediaDirectory)
	{
		const std::map<std::wstring, std::wstring> targets = KeptFonts::GetTargets(settingsPath);
		const auto target = targets.find(id);
		if (mediaDirectory.empty() || targets.end() == target)
			return L"";

		const std::wstring source = NSFile::GetDirectoryName(settingsPath) + FILE_SEPARATOR_STR + target->second;
		const std::wstring extension = XmlUtils::GetLower(NSFile::GetFileExtention(source));
		std::wstring name;
		int index = 0;
		do
			name = c_sPictureName + std::to_wstring(++index) + L"." + extension;
		while (NSFile::CFileBinary::Exists(mediaDirectory + FILE_SEPARATOR_STR + name));

		const bool isStored = IsPictureName(name) && NSFile::CFileBinary::Exists(source)
							  && NSFile::CFileBinary::Copy(source, mediaDirectory + FILE_SEPARATOR_STR + name);
		return isStored ? name : L"";
	}
	// Returns the target of the relationship. A picture that isn't there anymore has the one that Word gives it
	inline std::wstring RestorePicture(const std::wstring& name, const std::wstring& mediaDirectory, const std::wstring& partDirectory)
	{
		const std::wstring source = mediaDirectory + FILE_SEPARATOR_STR + name;
		const std::wstring directory = partDirectory + FILE_SEPARATOR_STR + L"media";
		if (!IsPictureName(name) || !NSFile::CFileBinary::Exists(source))
			return L"NULL";
		NSDirectory::CreateDirectories(directory);
		return NSFile::CFileBinary::Copy(source, directory + FILE_SEPARATOR_STR + name) ? L"media/" + name : L"NULL";
	}

	// rel: the relationship in the file. Empty: its other end isn't there
	inline std::wstring StoreRel(const std::wstring& settingsPath, const std::wstring& id, const std::wstring& rel, const std::wstring& mediaDirectory)
	{
		if (rel.empty())
			return L"";
		const std::wstring type = GetAttribute(rel, L"Type");
		const bool isExternal   = L"External" == GetAttribute(rel, L"TargetMode");
		std::wstring target     = GetAttribute(rel, L"Target");
		std::wstring content;
		if (!isExternal && IsPicture(type))
		{
			target = StorePicture(settingsPath, id, mediaDirectory);
			if (target.empty())
				return L"";
		}
		else if (!isExternal)
		{
			target = NSFile::GetFileName(target);
			if (std::wstring::npos == type.find(L"ecipientData")
				|| !NSFile::CFileBinary::ReadAllTextUtf8(NSFile::GetDirectoryName(settingsPath) + FILE_SEPARATOR_STR + target, content))
				return L"";
		}
		return L"<w:rel w:id=\"" + id + L"\" w:type=\"" + XmlUtils::EncodeXmlString(type)
			   + L"\" w:target=\"" + XmlUtils::EncodeXmlString(target) + L"\" w:external=\"" + (isExternal ? L"1" : L"0")
			   + L"\" w:content=\"" + XmlUtils::EncodeXmlString(content) + L"\"/>";
	}

	// settingsPath: word/settings.xml of the opened file. mediaDirectory: where the editor finds the files of the document
	inline std::wstring Collect(const std::wstring& settingsPath, const std::wstring& mediaDirectory = L"")
	{
		std::wstring settings, rels, fonts;
		std::map<std::wstring, std::wstring> storedRels;
		std::set<std::wstring> usedIds;

		const std::wstring directory = NSFile::GetDirectoryName(settingsPath);
		const std::wstring separator = FILE_SEPARATOR_STR;
		std::map<std::wstring, std::wstring> fileRels;
		for (const Element& rel : GetFileChildren(directory + separator + L"_rels" + separator + NSFile::GetFileName(settingsPath) + L".rels"))
			fileRels[GetAttribute(rel.second, L"Id")] = rel.second;

		for (const Element& element : GetFileChildren(settingsPath))
		{
			if (IsWrittenByEditor(element.first) || !HasKnownPrefix(element.first))
				continue;

			// Without the other end of its relationship an element makes the file invalid
			bool isComplete = true;
			std::set<std::wstring> elementIds;
			for (size_t pos = element.second.find(L" r:id=\""); isComplete && std::wstring::npos != pos; pos = element.second.find(L" r:id=\"", pos))
			{
				pos += 7;
				const std::wstring id = element.second.substr(pos, element.second.find(L'"', pos) - pos);
				elementIds.insert(id);
				if (0 == storedRels.count(id))
					storedRels[id] = StoreRel(settingsPath, id, fileRels[id], mediaDirectory);
				isComplete = !storedRels[id].empty();
			}
			if (!isComplete)
				continue;

			settings += element.second;
			for (const std::wstring& id : elementIds)
			{
				if (usedIds.insert(id).second)
					rels += storedRels[id];
			}
		}
		for (const Element& element : GetFileChildren(directory + separator + L"fontTable.xml"))
		{
			if (L"w:font" == element.first)
				fonts += element.second;
		}
		fonts = KeptFonts::Store(fonts, directory + separator + L"fontTable.xml", mediaDirectory);
		std::wstring styles;
		for (const Element& element : GetFileChildren(directory + separator + L"styles.xml"))
		{
			if (L"w:latentStyles" == element.first)
				styles = element.second;
		}
		return L"<w:kept><w:content><w:settings>" + settings + L"</w:settings><w:rels>" + rels + L"</w:rels><w:styles>" + styles + L"</w:styles><w:fonts>" + fonts
			   + L"</w:fonts></w:content></w:kept>";
	}

	// settings: what the editor saves. Without kept settings it is a new document, which gets the defaults
	inline std::wstring MergeSettings(const std::wstring& settings, const std::wstring& kept)
	{
		const size_t start = settings.find(L'>', settings.find(L"<w:settings"));
		const size_t end   = settings.rfind(L"</w:settings>");
		if (kept.empty() || std::wstring::npos == start || std::wstring::npos == end)
			return settings;

		const Elements keptElements = GetPart(kept, L"w:settings");
		std::set<std::wstring> names;
		Elements elements;
		for (const Element& element : keptElements)
		{
			names.insert(element.first);
			elements.push_back(element);
		}
		for (const Element& element : GetChildren(settings))
		{
			if (IsWrittenByEditor(element.first) || (IsAddedByEditor(element.first) && !names.count(element.first)))
				elements.push_back(element);
		}
		std::stable_sort(elements.begin(), elements.end(), [](const Element& first, const Element& second)
		{
			return GetPosition(first.first) < GetPosition(second.first);
		});

		std::wstring result = settings.substr(0, start + 1);
		for (const Element& element : elements)
			result += element.second;
		return result + settings.substr(end);
	}
	// Returns the names of the parts, which need a content type
	inline std::vector<std::wstring> WriteRels(const std::wstring& settingsPath, const std::wstring& kept, const std::wstring& mediaDirectory)
	{
		std::vector<std::wstring> parts;
		const Elements rels = kept.empty() ? Elements() : GetPart(kept, L"w:rels");
		if (rels.empty())
			return parts;

		const std::wstring directory = NSFile::GetDirectoryName(settingsPath);
		std::wstring xml = L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
						   L"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">";
		for (const Element& rel : rels)
		{
			// The name comes from the document
			bool isExternal         = L"1" == GetAttribute(rel.second, L"w:external");
			const std::wstring type = GetAttribute(rel.second, L"w:type");
			std::wstring target     = GetAttribute(rel.second, L"w:target");
			if (!isExternal && IsPicture(type))
			{
				target     = RestorePicture(target, mediaDirectory, directory);
				isExternal = L"NULL" == target;
			}
			else if (!isExternal)
			{
				target = L"recipients" + std::to_wstring(parts.size() + 1) + L".xml";
				NSFile::CFileBinary::SaveToFile(directory + FILE_SEPARATOR_STR + target, GetAttribute(rel.second, L"w:content"));
				parts.push_back(target);
			}
			xml += L"<Relationship Id=\"" + XmlUtils::EncodeXmlString(GetAttribute(rel.second, L"w:id"))
				+ L"\" Type=\"" + XmlUtils::EncodeXmlString(type)
				+ L"\" Target=\"" + XmlUtils::EncodeXmlString(target) + (isExternal ? L"\" TargetMode=\"External\"/>" : L"\"/>");
		}
		xml += L"</Relationships>";

		const std::wstring relsDirectory = directory + FILE_SEPARATOR_STR + L"_rels";
		NSDirectory::CreateDirectory(relsDirectory);
		NSFile::CFileBinary::SaveToFile(relsDirectory + FILE_SEPARATOR_STR + NSFile::GetFileName(settingsPath) + L".rels", xml);
		return parts;
	}
	// What Word shows of the styles that the document doesn't contain. A new document gets the defaults
	inline std::wstring GetLatentStyles(const std::wstring& kept, const std::wstring& defaults)
	{
		if (std::wstring::npos == kept.find(L"<w:styles>") && std::wstring::npos == kept.find(L"<w:styles/>"))
			return defaults;
		const Elements styles = GetPart(kept, L"w:styles");
		return styles.empty() ? L"" : styles.front().second;
	}
	// In the order of the file
	inline Elements GetFonts(const std::wstring& kept)
	{
		Elements result;
		for (const Element& font : kept.empty() ? Elements() : GetPart(kept, L"w:fonts"))
			result.push_back(Element(GetAttribute(font.second, L"w:name"), font.second));
		return result;
	}
	// Writes the files of embedded fonts and the relationships of partDirectory/fontTable.xml
	inline void RestoreEmbeddedFonts(Elements& fonts, const std::wstring& mediaDirectory, const std::wstring& partDirectory)
	{
		std::wstring rels;
		int count = 0;
		KeptFonts::CRestorer restorer(mediaDirectory, partDirectory, [&](const std::wstring& target)
		{
			const std::wstring id = L"rId" + std::to_wstring(++count);
			rels += L"<Relationship Id=\"" + id + L"\" Type=\"" + KeptFonts::c_sRelationType + L"\" Target=\"" + target + L"\"/>";
			return id;
		});
		for (Element& font : fonts)
			font.second = restorer.Restore(font.second);
		if (rels.empty())
			return;

		const std::wstring relsDirectory = partDirectory + FILE_SEPARATOR_STR + L"_rels";
		NSDirectory::CreateDirectories(relsDirectory);
		NSFile::CFileBinary::SaveToFile(relsDirectory + FILE_SEPARATOR_STR + L"fontTable.xml.rels",
			L"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>"
			L"<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">" + rels + L"</Relationships>");
	}
}
}
