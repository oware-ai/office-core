/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <functional>
#include <map>
#include <string>
#include <vector>

#include "../../DesktopEditor/common/Base64.h"
#include "../../DesktopEditor/common/File.h"
#include "../DocxFormat/ContentTypes.h"
#include "../Common/ReadPart.h"
#include "../DocxFormat/File.h"
#include "../DocxFormat/IFileContainer.h"
#include "../DocxFormat/Rels.h"

namespace OOX
{
namespace Spreadsheet
{
	// Small parts with binary data that an element of a sheet points to: values that add-ins store with it
	// (customProperties) and the settings of a printer (pageSetup). In the kept XML the data is in the attribute data
	// (base64) instead of a relationship
	namespace KeptProperties
	{
		inline const FileType& CustomProperty()
		{
			static const FileType oType(L"../customProperty", L"customProperty.bin", L"application/vnd.openxmlformats-officedocument.spreadsheetml.customProperty",
				L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/customProperty", L"customProperty", true, true);
			return oType;
		}
		inline const FileType& PrinterSettings()
		{
			static const FileType oType(L"../printerSettings", L"printerSettings.bin", L"application/vnd.openxmlformats-officedocument.spreadsheetml.printerSettings",
				L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/printerSettings", L"printerSettings", true, true);
			return oType;
		}

		class CFile : public OOX::File
		{
		public:
			CFile(OOX::Document* pMain, const FileType& oType, std::vector<BYTE> arData) : OOX::File(pMain), m_oType(oType), m_arData(std::move(arData))
			{
			}
			virtual void read(const CPath&)
			{
			}
			virtual void write(const CPath& oPath, const CPath& oDirectory, CContentTypes& oContent) const
			{
				NSFile::CFileBinary oFile;
				if (!oFile.CreateFileW(oPath.GetPath()))
					return;
				if (!m_arData.empty())
					oFile.WriteFile(m_arData.data(), (DWORD)m_arData.size());
				oFile.CloseFile();
				oContent.Registration(type().OverrideType(), oDirectory, oPath.GetFilename());
			}
			virtual const FileType type() const
			{
				return m_oType;
			}
			virtual const CPath DefaultDirectory() const
			{
				return type().DefaultDirectory();
			}
			virtual const CPath DefaultFileName() const
			{
				return type().DefaultFileName();
			}

		private:
			const FileType& m_oType;
			std::vector<BYTE> m_arData;
		};

		// Empty if an attribute has no new value
		inline std::wstring Replace(std::wstring sXml, const std::wstring& sOld, const std::wstring& sNew, const std::function<bool(std::wstring&)>& getValue)
		{
			const std::wstring sOldStart = L" " + sOld + L"=\"", sNewStart = L" " + sNew + L"=\"";
			for (size_t nPos = sXml.find(sOldStart); std::wstring::npos != nPos; nPos = sXml.find(sOldStart, nPos))
			{
				const size_t nValue = nPos + sOldStart.length();
				const size_t nEnd = sXml.find(L'"', nValue);
				if (std::wstring::npos == nEnd)
					return L"";
				std::wstring sValue = sXml.substr(nValue, nEnd - nValue);
				if (!getValue(sValue))
					return L"";
				sXml.replace(nPos, nEnd - nPos, sNewStart + sValue);
				nPos += sNewStart.length() + sValue.length();
			}
			return sXml;
		}

		// False if it isn't a part of this type
		inline bool ReadBase64(const CPath& oPart, const std::wstring& sId, const std::wstring& sRelationType, std::wstring& sData)
		{
			CRels oRels(oPart);
			Rels::CRelationShip* pRelation = nullptr;
			oRels.GetRel(RId(sId), &pRelation);
			BYTE* pData = nullptr;
			DWORD nSize = 0;
			if (!pRelation || pRelation->IsExternal() || sRelationType != pRelation->Type()
				|| !IsInPackage((oPart.GetDirectory() / pRelation->Target()).GetPath(), oPart.GetPath())
				|| !NSFile::CFileBinary::ReadAllBytes((oPart.GetDirectory() / pRelation->Target()).GetPath(), &pData, nSize))
				return false;

			int nLength = NSBase64::Base64EncodeGetRequiredLength((int)nSize, NSBase64::B64_BASE64_FLAG_NOCRLF);
			std::string sBase64(nLength, '\0');
			const bool bRes = 0 == nSize || NSBase64::Base64Encode(pData, (int)nSize, (BYTE*)&sBase64[0], &nLength, NSBase64::B64_BASE64_FLAG_NOCRLF);
			delete[] pData;
			sData = 0 == nSize ? L"" : std::wstring(sBase64.begin(), sBase64.begin() + nLength);
			return bRes;
		}
		inline bool Decode(const std::wstring& sValue, std::vector<BYTE>& arData)
		{
			const std::string sData(sValue.begin(), sValue.end());
			int nSize = NSBase64::Base64DecodeGetRequiredLength((int)sData.size());
			arData.assign(nSize + 1, 0);
			if (!sData.empty() && !NSBase64::Base64Decode(sData.c_str(), (int)sData.size(), arData.data(), &nSize))
				return false;
			arData.resize(sData.empty() ? 0 : nSize);
			return true;
		}

		// sPart: the sheet in the opened file
		inline std::wstring Store(const std::wstring& sXml, const CPath& oPart, const FileType& oType = CustomProperty())
		{
			return Replace(sXml, L"r:id", L"data", [&](std::wstring& sValue)
			{
				return ReadBase64(oPart, sValue, oType.RelationType(), sValue);
			});
		}
		inline std::wstring Restore(const std::wstring& sXml, OOX::IFileContainer& oSheet, OOX::Document* pMain, const FileType& oType = CustomProperty())
		{
			return Replace(sXml, L"data", L"r:id", [&](std::wstring& sValue)
			{
				std::vector<BYTE> arData;
				if (!Decode(sValue, arData))
					return false;

				smart_ptr<OOX::File> pFile(new CFile(pMain, oType, std::move(arData)));
				sValue = oSheet.Add(pFile).ToString();
				return true;
			});
		}
	}
}
}
