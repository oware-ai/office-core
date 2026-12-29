/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>

#include "../../DesktopEditor/common/File.h"
#include "../../DesktopEditor/xml/include/xmlutils.h"
#include "../SystemUtility/SystemUtility.h"

namespace OOX
{
	// Of the element that oReader is at. Empty if there is no such attribute
	inline std::wstring ReadAttribute(XmlUtils::CXmlLiteReader& oReader, const std::wstring& sName)
	{
		std::wstring sValue;
		for (bool bNext = oReader.MoveToFirstAttribute(); bNext; bNext = oReader.MoveToNextAttribute())
		{
			if (sName == oReader.GetName())
			{
				sValue = oReader.GetText();
				break;
			}
		}
		oReader.MoveToElement();
		return sValue;
	}

	// The target of a relationship can be any path of this computer. sPart: a part of the unpacked file
	inline bool IsInPackage(const std::wstring& sFile, const std::wstring& sPart)
	{
		const std::wstring sSeparator = FILE_SEPARATOR_STR;
		std::wstring sRoot = CPath(sPart).GetDirectory(false);
		while (!sRoot.empty() && !NSFile::CFileBinary::Exists(sRoot + sSeparator + L"[Content_Types].xml"))
		{
			const size_t nPos = sRoot.rfind(sSeparator);
			sRoot = std::wstring::npos == nPos ? L"" : sRoot.substr(0, nPos);
		}
		return !sRoot.empty() && 0 == CPath(sFile).GetPath().find(sRoot + sSeparator);
	}
}
