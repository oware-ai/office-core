/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <cstring>
#include <cwchar>
#include <locale>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../../XlsFile/Format/Auxiliary/HelpFunc.h"
#include "../../../DesktopEditor/common/Types.h"
#include "../../../DesktopEditor/common/File.h"
#include "../../../OOXML/Base/Base.h"
#include "../../../OOXML/Base/Unit.h"

namespace OLEPS
{
	// The properties that users and companies define: the second set of DocumentSummaryInformation ([MS-OSHARED] 2.3.3.2.3)
	class CCustomProperties
	{
	public:
		// data: the stream, offset: where the set begins
		void Read(const std::vector<BYTE>& data, size_t offset)
		{
			_UINT32 size = 0, count = 0;
			if (offset > data.size() || !Get(data, offset, size) || !Get(data, offset + 4, count))
				return;
			std::map<_UINT32, size_t> offsets;
			for (_UINT32 i = 0; i < count; ++i)
			{
				_UINT32 id = 0, position = 0;
				if (!Get(data, offset + 8 + 8 * (size_t)i, id) || !Get(data, offset + 12 + 8 * (size_t)i, position))
					break;
				offsets.emplace(id, offset + position);
			}
			unsigned short codePage = 1252;
			if (offsets.count(ID_CODE_PAGE))
				Get(data, offsets[ID_CODE_PAGE] + 4, codePage);

			std::map<_UINT32, std::wstring> names;
			if (offsets.count(ID_DICTIONARY))
				ReadNames(data, offsets[ID_DICTIONARY], codePage, names);

			for (const auto& name : names)
			{
				if (name.first < ID_FIRST || name.first >= ID_LINK || name.second.empty() || !offsets.count(name.first))
					continue;
				Property property;
				property.name = name.second;
				if (!ReadValue(data, offsets[name.first], codePage, property))
					continue;
				Property link; // the bookmark or the name that the value comes from
				if (offsets.count(ID_LINK | name.first) && ReadValue(data, offsets[ID_LINK | name.first], codePage, link))
					property.link = link.value;

				if (L"_PID_LINKBASE" == property.name)
					m_sHyperlinkBase = property.value;
				else if (L"_PID_HLINKS" != property.name && L"_PID_GUID" != property.name) // the links of the document, and an id
					m_arProperties.push_back(property);
			}
		}
		const std::wstring& GetHyperlinkBase() const { return m_sHyperlinkBase; }

		// docProps/custom.xml without the XML declaration, empty if there are none
		std::wstring GetXml() const
		{
			if (m_arProperties.empty())
				return L"";
			std::wstring result = L"<Properties xmlns=\"http://schemas.openxmlformats.org/officeDocument/2006/custom-properties\""
								  L" xmlns:vt=\"http://schemas.openxmlformats.org/officeDocument/2006/docPropsVTypes\">";
			int id = ID_FIRST;
			for (const Property& property : m_arProperties)
			{
				result += L"<property fmtid=\"{D5CDD505-2E9C-101B-9397-08002B2CF9AE}\" pid=\"" + std::to_wstring(id++) + L"\" name=\"" + XmlUtils::EncodeXmlString(property.name) + L"\"";
				if (!property.link.empty())
					result += L" linkTarget=\"" + XmlUtils::EncodeXmlString(property.link) + L"\"";
				result += L"><vt:" + property.type + L">" + XmlUtils::EncodeXmlString(property.value) + L"</vt:" + property.type + L"></property>";
			}
			return result + L"</Properties>";
		}

	private:
		struct Property
		{
			std::wstring name, link, type, value;
		};
		static const _UINT32 ID_DICTIONARY = 0, ID_CODE_PAGE = 1, ID_FIRST = 2, ID_LINK = 0x01000000;
		static const unsigned short CODE_PAGE_UTF16 = 1200;

		std::vector<Property> m_arProperties;
		std::wstring m_sHyperlinkBase;

		template<class T> static bool Get(const std::vector<BYTE>& data, size_t offset, T& value)
		{
			if (offset > data.size() || data.size() - offset < sizeof(T))
				return false;
			memcpy(&value, data.data() + offset, sizeof(T));
			return true;
		}
		// size: in bytes
		static bool GetText(const std::vector<BYTE>& data, size_t offset, size_t size, unsigned short codePage, std::wstring& text)
		{
			if (offset > data.size() || data.size() - offset < size)
				return false;
			if (CODE_PAGE_UTF16 == codePage)
				text = 0 == size / 2 ? L"" : NSFile::CUtf8Converter::GetWStringFromUTF16(ToUtf16(data, offset, size / 2).data(), (LONG)(size / 2));
			else
				text = 0 == size ? L"" : STR::toStdWString(std::string((const char*)data.data() + offset, size), codePage);
			const size_t end = text.find(L'\0');
			if (std::wstring::npos != end)
				text.resize(end);
			return true;
		}
		static std::vector<unsigned short> ToUtf16(const std::vector<BYTE>& data, size_t offset, size_t length)
		{
			std::vector<unsigned short> result(length);
			memcpy(result.data(), data.data() + offset, 2 * length);
			return result;
		}
		static void ReadNames(const std::vector<BYTE>& data, size_t offset, unsigned short codePage, std::map<_UINT32, std::wstring>& names)
		{
			_UINT32 count = 0;
			if (!Get(data, offset, count))
				return;
			offset += 4;
			for (_UINT32 i = 0; i < count; ++i)
			{
				_UINT32 id = 0, length = 0;
				if (!Get(data, offset, id) || !Get(data, offset + 4, length))
					return;
				const size_t size = CODE_PAGE_UTF16 == codePage ? 2 * (size_t)length : length;
				if (!GetText(data, offset + 8, size, codePage, names[id]))
				{
					names.erase(id);
					return;
				}
				offset += 8 + (CODE_PAGE_UTF16 == codePage ? (size + 3) / 4 * 4 : size);
			}
		}
		template<class T> static bool GetNumber(const std::vector<BYTE>& data, size_t offset, const wchar_t* type, Property& property)
		{
			T value = 0;
			if (!Get(data, offset, value))
				return false;
			property.type = type;
			property.value = std::to_wstring(value);
			return true;
		}
		static std::wstring GetDouble(double value)
		{
			for (int precision = 15; ; ++precision) // the shortest text that gives the same number
			{
				std::wstringstream text;
				text.imbue(std::locale::classic());
				text.precision(precision);
				text << value;
				double check = 0;
				std::wstringstream reader(text.str());
				reader.imbue(std::locale::classic());
				reader >> check;
				if (check == value || precision >= 17)
					return text.str();
			}
		}
		static std::wstring GetTime(_UINT64 time)
		{
			const _UINT64 seconds = time / 10000000;
			// Days since 0000-03-01, 1601-01-01 is 584694 of them
			const _UINT64 days = seconds / 86400 + 584694, era = days / 146097, day = days - era * 146097;
			const _UINT64 year = (day - day / 1460 + day / 36524 - day / 146096) / 365, dayOfYear = day - (365 * year + year / 4 - year / 100), month = (5 * dayOfYear + 2) / 153;
			wchar_t text[64] = {};
			swprintf(text, 64, L"%04d-%02d-%02dT%02d:%02d:%02dZ", (int)(year + era * 400 + (month >= 10 ? 1 : 0)), (int)(month < 10 ? month + 3 : month - 9),
				(int)(dayOfYear - (153 * month + 2) / 5 + 1), (int)(seconds / 3600 % 24), (int)(seconds / 60 % 60), (int)(seconds % 60));
			return text;
		}
		static bool ReadValue(const std::vector<BYTE>& data, size_t offset, unsigned short codePage, Property& property)
		{
			unsigned short type = 0;
			if (!Get(data, offset, type))
				return false;
			offset += 4;
			_UINT32 length = 0;
			switch (type)
			{
				case 0x02: return GetNumber<short>(data, offset, L"i2", property);
				case 0x03:
				case 0x16: return GetNumber<_INT32>(data, offset, L"i4", property);
				case 0x13:
				case 0x17: return GetNumber<_UINT32>(data, offset, L"ui4", property);
				case 0x14: return GetNumber<long long>(data, offset, L"i8", property);
				case 0x15: return GetNumber<unsigned long long>(data, offset, L"ui8", property);
				case 0x04:
				{
					float value = 0;
					property.type = L"r4";
					return Get(data, offset, value) && !(property.value = GetDouble(value)).empty();
				}
				case 0x05:
				{
					double value = 0;
					property.type = L"r8";
					return Get(data, offset, value) && !(property.value = GetDouble(value)).empty();
				}
				case 0x0B:
				{
					unsigned short value = 0;
					if (!Get(data, offset, value))
						return false;
					property.type = L"bool";
					property.value = value ? L"true" : L"false";
					return true;
				}
				case 0x40:
				{
					_UINT64 value = 0;
					if (!Get(data, offset, value) || value > 2650467743990000000ULL) // the year 9999
						return false;
					property.type = L"filetime";
					property.value = GetTime(value);
					return true;
				}
				case 0x1E:
				case 0x1F:
					property.type = L"lpwstr";
					return Get(data, offset, length) && GetText(data, offset + 4, 0x1F == type ? 2 * (size_t)length : length, 0x1F == type ? CODE_PAGE_UTF16 : codePage, property.value);
				case 0x41: // only the base of the links is text
					property.type = L"lpwstr";
					return L"_PID_LINKBASE" == property.name && Get(data, offset, length) && GetText(data, offset + 4, length, CODE_PAGE_UTF16, property.value);
				default:
					return false;
			}
		}
	};
} // namespace OLEPS
