/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "../../Common/SimpleTypes_Shared.h"
#include "../../Common/SimpleTypes_Spreadsheet.h"
#include "Borders.h"
#include "CellStyles.h"
#include "dxf.h"
#include "Fills.h"
#include "Fonts.h"
#include "NumFmts.h"
#include "Styles.h"
#include "Xfs.h"

namespace OOX
{
namespace Spreadsheet
{
	// Copies the formats of cells from one workbook to another. Sheets that the editor can't show are kept with the
	// formats that they use, because the numbers of the formats are others in the saved file
	class CStylesCopy
	{
	public:
		CStylesCopy(const CStyles& oFrom, CStyles& oTo) : m_oFrom(oFrom), m_oTo(oTo)
		{
		}
		// The numbers of the same formats in the other workbook, or -1
		int CopyCellFormat(const size_t nFrom)
		{
			const auto oFound = m_mapCellFormats.find(nFrom);
			if (m_mapCellFormats.end() != oFound)
				return oFound->second;
			const int nTo = CopyXf(m_oFrom.m_oCellXfs, nFrom, m_oTo.m_oCellXfs, m_mapXfs, true);
			m_mapCellFormats[nFrom] = nTo;
			return nTo;
		}
		int CopyDifferentialFormat(const size_t nFrom)
		{
			return Copy(m_oFrom.m_oDxfs, nFrom, m_oTo.m_oDxfs, m_mapDxfs);
		}

		static std::wstring ToXml(const CStyles& oStyles)
		{
			return Element(L"styleSheet", XmlOf(static_cast<const WritingElement&>(oStyles)));
		}
		static bool FromXml(const std::wstring& sXml, CStyles& oStyles)
		{
			XmlUtils::CXmlLiteReader oReader;
			if (sXml.empty() || !oReader.FromString(sXml) || !oReader.ReadNextNode())
				return false;
			oStyles.fromXML(oReader);
			return true;
		}

	private:
		typedef std::map<std::wstring, int> Indexes;

		static std::wstring Element(const std::wstring& sName, const std::wstring& sContent)
		{
			return L"<" + sName + L" xmlns=\"http://schemas.openxmlformats.org/spreadsheetml/2006/main\""
				L" xmlns:mc=\"http://schemas.openxmlformats.org/markup-compatibility/2006\""
				L" xmlns:x14ac=\"http://schemas.microsoft.com/office/spreadsheetml/2009/9/ac\""
				L" xmlns:x16r2=\"http://schemas.microsoft.com/office/spreadsheetml/2015/02/main\">" + sContent + L"</" + sName + L">";
		}
		static std::wstring XmlOf(const WritingElement& oItem)
		{
			NSStringUtils::CStringBuilder oWriter;
			oItem.toXML(oWriter);
			return oWriter.GetData();
		}
		template<class T> static T* Read(const std::wstring& sXml)
		{
			XmlUtils::CXmlLiteReader oReader;
			if (!oReader.FromString(Element(L"item", sXml)) || !oReader.ReadNextNode() || !oReader.ReadNextNode())
				return nullptr;
			T* pItem = new T();
			pItem->fromXML(oReader);
			return pItem;
		}
		template<class TList> static auto Get(const nullable<TList>& oList, const size_t nIndex) -> decltype(oList->m_arrItems[0] + 0)
		{
			return oList.IsInit() && nIndex < oList->m_arrItems.size() ? oList->m_arrItems[nIndex] : nullptr;
		}
		static size_t Number(const nullable<SimpleTypes::CUnsignedDecimalNumber>& oNumber)
		{
			return oNumber.IsInit() ? oNumber->GetValue() : 0;
		}
		static void SetNumber(nullable<SimpleTypes::CUnsignedDecimalNumber>& oNumber, const size_t nValue)
		{
			oNumber.Init();
			oNumber->SetValue((unsigned int)nValue);
		}
		template<class TList, class T> static int Add(nullable<TList>& oList, T* pItem)
		{
			if (!oList.IsInit())
				oList.Init();
			oList->m_arrItems.push_back(pItem);
			SetNumber(oList->m_oCount, oList->m_arrItems.size());
			return (int)oList->m_arrItems.size() - 1;
		}
		// Takes pItem. The same item is not added again
		template<class TList, class T> static int FindOrAdd(nullable<TList>& oList, T* pItem, Indexes& mapIndexes)
		{
			if (mapIndexes.empty() && oList.IsInit())
			{
				for (size_t i = 0; i < oList->m_arrItems.size(); ++i)
				{
					if (nullptr != oList->m_arrItems[i])
						mapIndexes.insert(std::make_pair(XmlOf(*oList->m_arrItems[i]), (int)i));
				}
			}
			const std::wstring sXml = XmlOf(*pItem);
			const auto oFound = mapIndexes.find(sXml);
			if (mapIndexes.end() != oFound)
			{
				delete pItem;
				return oFound->second;
			}
			return mapIndexes[sXml] = Add(oList, pItem);
		}
		template<class TList> static int Copy(const nullable<TList>& oFrom, const size_t nFrom, nullable<TList>& oTo, Indexes& mapIndexes)
		{
			const auto pFrom = Get(oFrom, nFrom);
			auto pItem = nullptr == pFrom ? nullptr : ReadCopy(*pFrom);
			return nullptr == pItem ? -1 : FindOrAdd(oTo, pItem, mapIndexes);
		}
		template<class T> static T* ReadCopy(const T& oItem)
		{
			return Read<T>(XmlOf(oItem));
		}

		template<class TList> static int CopyPart(const nullable<TList>& oFrom, nullable<SimpleTypes::CUnsignedDecimalNumber>& oNumber,
			nullable<TList>& oTo, Indexes& mapIndexes)
		{
			const int nTo = oNumber.IsInit() ? Copy(oFrom, oNumber->GetValue(), oTo, mapIndexes) : -1;
			if (0 <= nTo)
				SetNumber(oNumber, nTo);
			else
				oNumber.reset();
			return nTo;
		}
		template<class TList> int CopyXf(const nullable<TList>& oFrom, const size_t nFrom, nullable<TList>& oTo, Indexes& mapIndexes, const bool bCell)
		{
			const CXfs* pFrom = Get(oFrom, nFrom);
			CXfs* pXf = nullptr == pFrom ? nullptr : ReadCopy(*pFrom);
			if (nullptr == pXf)
				return -1;
			CopyPart(m_oFrom.m_oFonts, pXf->m_oFontId, m_oTo.m_oFonts, m_mapFonts);
			CopyPart(m_oFrom.m_oFills, pXf->m_oFillId, m_oTo.m_oFills, m_mapFills);
			CopyPart(m_oFrom.m_oBorders, pXf->m_oBorderId, m_oTo.m_oBorders, m_mapBorders);
			if (pXf->m_oNumFmtId.IsInit())
				SetNumber(pXf->m_oNumFmtId, CopyNumberFormat(pXf->m_oNumFmtId->GetValue()));
			// Points to another part of the workbook
			pXf->m_oXfComplementIndex.reset();
			pXf->m_oCellControl.reset();
			if (bCell)
				SetNumber(pXf->m_oXfId, CopyStyle(Number(pXf->m_oXfId)));
			else
				pXf->m_oXfId.reset();
			return FindOrAdd(oTo, pXf, mapIndexes);
		}

		static const CNumFmt* FindNumberFormat(const nullable<CNumFmts>& oList, const size_t nId)
		{
			if (oList.IsInit())
			{
				for (const CNumFmt* pItem : oList->m_arrItems)
				{
					if (nullptr != pItem && pItem->m_oNumFmtId.IsInit() && nId == pItem->m_oNumFmtId->GetValue())
						return pItem;
				}
			}
			return nullptr;
		}
		size_t CopyNumberFormat(const size_t nFrom)
		{
			const size_t nFirstOwn = 164; // those before are built in
			const CNumFmt* pFrom = FindNumberFormat(m_oFrom.m_oNumFmts, nFrom);
			if (nullptr == pFrom || !pFrom->m_oFormatCode.IsInit())
				return nFrom < nFirstOwn ? nFrom : 0;
			size_t nNext = nFirstOwn;
			if (m_oTo.m_oNumFmts.IsInit())
			{
				for (const CNumFmt* pItem : m_oTo.m_oNumFmts->m_arrItems)
				{
					if (nullptr == pItem || !pItem->m_oNumFmtId.IsInit())
						continue;
					if (pItem->m_oFormatCode.IsInit() && *pItem->m_oFormatCode == *pFrom->m_oFormatCode)
						return pItem->m_oNumFmtId->GetValue();
					nNext = std::max(nNext, (size_t)pItem->m_oNumFmtId->GetValue() + 1);
				}
			}
			CNumFmt* pItem = ReadCopy(*pFrom);
			if (nullptr == pItem)
				return 0;
			SetNumber(pItem->m_oNumFmtId, nNext);
			Add(m_oTo.m_oNumFmts, pItem);
			return nNext;
		}

		static bool IsSameStyle(const CCellStyle& oFirst, const CCellStyle& oSecond)
		{
			if (oFirst.m_oBuiltinId.IsInit() && oSecond.m_oBuiltinId.IsInit())
				return oFirst.m_oBuiltinId->GetValue() == oSecond.m_oBuiltinId->GetValue() && Number(oFirst.m_oILevel) == Number(oSecond.m_oILevel);
			return oFirst.m_oName.IsInit() && oSecond.m_oName.IsInit() && *oFirst.m_oName == *oSecond.m_oName;
		}
		// The style with a name that the format belongs to
		size_t CopyStyle(const size_t nFrom)
		{
			const auto oKnown = m_mapStyles.find(nFrom);
			if (m_mapStyles.end() != oKnown)
				return oKnown->second;
			size_t& nTo = m_mapStyles[nFrom];
			nTo = 0;
			const CCellStyle* pFrom = nullptr;
			if (m_oFrom.m_oCellStyles.IsInit())
			{
				for (const CCellStyle* pItem : m_oFrom.m_oCellStyles->m_arrItems)
				{
					if (nullptr != pItem && nullptr == pFrom && nFrom == Number(pItem->m_oXfId))
						pFrom = pItem;
				}
			}
			if (nullptr == pFrom)
				return nTo;
			if (m_oTo.m_oCellStyles.IsInit())
			{
				for (const CCellStyle* pItem : m_oTo.m_oCellStyles->m_arrItems)
				{
					if (nullptr != pItem && IsSameStyle(*pFrom, *pItem))
						return nTo = Number(pItem->m_oXfId);
				}
			}
			// Every style has a format of its own, also when it is the same as that of another style
			Indexes mapNone;
			mapNone[L""] = 0;
			const int nXf = CopyXf(m_oFrom.m_oCellStyleXfs, nFrom, m_oTo.m_oCellStyleXfs, mapNone, false);
			CCellStyle* pStyle = 0 > nXf ? nullptr : ReadCopy(*pFrom);
			if (nullptr == pStyle)
				return nTo;
			SetNumber(pStyle->m_oXfId, nXf);
			Add(m_oTo.m_oCellStyles, pStyle);
			return nTo = nXf;
		}

		const CStyles& m_oFrom;
		CStyles& m_oTo;
		std::map<size_t, int> m_mapCellFormats;
		std::map<size_t, size_t> m_mapStyles;
		Indexes m_mapXfs, m_mapDxfs, m_mapFonts, m_mapFills, m_mapBorders;
	};
}
}
