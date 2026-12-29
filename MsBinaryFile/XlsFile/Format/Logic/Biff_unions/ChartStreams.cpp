/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "ChartStreams.h"
#include "../../../../../OfficeUtils/src/OfficeUtils.h"

#include <array>
#include <map>

#include "GELFRAME.h"
#include "SHAPEPROPS.h"
#include "TEXTPROPS.h"
#include "../Biff_records/AreaFormat.h"
#include "../Biff_records/Font.h"
#include "../Biff_records/GelFrame.h"
#include "../Biff_records/LineFormat.h"
#include "../Biff_records/MarkerFormat.h"
#include "../Biff_records/RichTextStream.h"
#include "../Biff_records/ShapePropsStream.h"
#include "../Biff_records/Text.h"
#include "../Biff_records/TextPropsStream.h"
#include "../Biff_records/Tick.h"
#include "../../../../../DesktopEditor/common/File.h"
#include "../../../../../DesktopEditor/xml/include/xmlutils.h"

namespace XLS
{
	namespace ChartStreams
	{
		namespace
		{
			void Add8(std::string& sData, unsigned int nValue)	{ sData += (char)(nValue & 0xFF); }
			void Add16(std::string& sData, unsigned int nValue)	{ Add8(sData, nValue); Add8(sData, nValue >> 8); }
			void Add32(std::string& sData, unsigned int nValue)	{ Add16(sData, nValue); Add16(sData, nValue >> 16); }

			unsigned int Get(const std::string& sData, size_t nPos, size_t nSize)
			{
				unsigned int nValue = 0;
				for (size_t i = 0; i < nSize; ++i)
					nValue |= (unsigned int)(unsigned char)sData[nPos + i] << (8 * i);
				return nValue;
			}

			void AddText(std::string& sData, const std::wstring& sText)
			{
				for (wchar_t nChar : sText)
				{
					unsigned int nCode = (unsigned int)nChar;
					if (nCode > 0xFFFF)
					{
						nCode -= 0x10000;
						Add16(sData, 0xD800 + (nCode >> 10));
						nCode = 0xDC00 + (nCode & 0x3FF);
					}
					Add16(sData, nCode);
				}
			}

			void AddFont(std::string& sData, const Font& oFont, _UINT32 nColor)
			{
				AddText(sData, oFont.fontName);
				Add32(sData, oFont.dyHeight);
				Add32(sData, (oFont.fItalic ? 0x02 : 0) | (oFont.fStrikeOut ? 0x80 : 0));
				Add16(sData, oFont.bls);
				Add16(sData, oFont.sss);
				Add8(sData, oFont.uls);
				Add8(sData, oFont.bFamily);
				Add8(sData, oFont.bCharSet);
				Add8(sData, 0);
				Add32(sData, nColor);
			}

			typedef std::map<unsigned int, std::pair<_UINT32, std::string>> FillProperties;

			// The property tables of a GelFrame record: number and value, then the data of the properties that have some
			void ReadFill(const std::string& sRecord, FillProperties& mapProperties)
			{
				size_t nPos = 0;
				while (nPos + 8 <= sRecord.size())
				{
					const size_t nCount	= Get(sRecord, nPos, 2) >> 4;
					const size_t nSize	= Get(sRecord, nPos + 4, 4);
					const size_t nStart	= nPos + 8;

					if (nSize > sRecord.size() - nStart || nCount * 6 > nSize) return;

					size_t nData = nStart + nCount * 6;
					for (size_t i = 0; i < nCount; ++i)
					{
						const unsigned int	nId		= Get(sRecord, nStart + i * 6, 2);
						const _UINT32		nValue	= Get(sRecord, nStart + i * 6 + 2, 4);

						std::string sComplex;
						if (nId & 0x8000)
						{
							if (nValue > nStart + nSize - nData) return;
							sComplex = sRecord.substr(nData, nValue);
							nData += nValue;
						}
						mapProperties[nId & 0x3FFF] = std::make_pair(nValue, sComplex);
					}
					nPos = nStart + nSize;
				}
			}

			void AddFill(std::string& sData, const GelFrame& oFill)
			{
				static const std::map<unsigned int, _UINT32> mapDefaults =
				{
					{ 0x181, 0xFFFFFF }, { 0x182, 0x10000 }, { 0x183, 0xFFFFFF }, { 0x184, 0x10000 }, { 0x185, 0x20000000 },
					{ 0x19C, 0x40000003 }, { 0x19E, 0xFFFFFFFF }, { 0x19F, 0xFFFFFFFF }, { 0x1A0, 0x20000000 }, { 0x1A2, 0xFFFFFFFF },
					{ 0x1A3, 0xFFFFFFFF }, { 0x1A4, 0x20000000 }, { 0x1A6, 0xFFFFFFFF }, { 0x1A7, 0xFFFFFFFF }
				};
				FillProperties mapProperties;
				for (const std::string& sRecord : oFill.raw_)
					ReadFill(sRecord, mapProperties);

				for (unsigned int nId = 0x180; nId <= 0x1A7; ++nId)
				{
					if (nId == 0x19D) continue;

					Add32(sData, nId);

					const auto pFind = mapProperties.find(nId);
					if (pFind == mapProperties.end())
					{
						const auto pDefault = mapDefaults.find(nId);
						Add32(sData, pDefault == mapDefaults.end() ? 0 : pDefault->second);
						continue;
					}
					// A picture counts by its identifier, a list by its elements
					const std::string&	sComplex	= pFind->second.second;
					const size_t		nHeader		= nId == 0x186 ? 8 : 6;

					if (sComplex.size() > nHeader)	sData += sComplex.substr(nHeader, nId == 0x186 ? 16 : std::string::npos);
					else							Add32(sData, pFind->second.first);
				}

				const auto		pFlags = mapProperties.find(0x1BF);
				const _UINT32	nFlags = pFlags == mapProperties.end() ? 0 : pFlags->second.first;

				const auto AddFlag = [&](unsigned int nId, int nBit, _UINT32 nDefault)
				{
					Add32(sData, nId);
					Add32(sData, (nFlags >> (nBit + 16)) & 1 ? (nFlags >> nBit) & 1 : nDefault);
				};
				AddFlag(0x1BB, 4, 1);	// filled
				AddFlag(0x1BD, 2, 1);	// fill the shape
				AddFlag(0x1BE, 1, 0);	// fill its rectangle
			}

			// Puts the characters of sText in place of the ones in the runs; a line break and the end of a paragraph are one each.
			// False when there are more or fewer of them than the text has.
			bool FillText(std::string& sXml, const std::wstring& sText)
			{
				std::string	sResult;
				size_t		nXml = 0, nText = 0;

				while (true)
				{
					const size_t nOpen = sXml.find('<', nXml);
					if (nOpen == std::string::npos) break;

					const size_t nClose = sXml.find('>', nOpen);
					if (nClose == std::string::npos) return false;

					const std::string sTag = sXml.substr(nOpen, nClose - nOpen + 1);
					sResult += sXml.substr(nXml, nClose + 1 - nXml);
					nXml = nClose + 1;

					if (sTag == "</a:br>" || (0 == sTag.compare(0, 5, "<a:br") && sTag[sTag.size() - 2] == '/') ||
						(sTag == "</a:p>" && sXml.find("<a:p>", nXml) != std::string::npos))
					{
						if (nText >= sText.size() || (sText[nText] != L'\n' && sText[nText] != L'\r')) return false;
						++nText;
					}
					else if (sTag == "<a:t>")
					{
						const size_t nEnd = sXml.find("</a:t>", nXml);
						if (nEnd == std::string::npos) return false;

						const size_t nLength = NSFile::CUtf8Converter::GetUnicodeStringFromUTF8((BYTE*)sXml.c_str() + nXml, (LONG)(nEnd - nXml)).length();
						if (nLength > sText.size() - nText) return false;

						sResult += U_TO_UTF8(XmlUtils::EncodeXmlString(sText.substr(nText, nLength)));
						nText	+= nLength;
						nXml	= nEnd;
					}
				}
				sResult += sXml.substr(nXml);
				sXml.swap(sResult);
				return nText == sText.size();
			}

			const GelFrame* GetFill(const BaseObjectPtr& pFill)
			{
				const GELFRAME* pFrame = dynamic_cast<const GELFRAME*>(pFill.get());
				return pFrame ? dynamic_cast<const GelFrame*>(pFrame->m_GelFrame.get()) : NULL;
			}

			// Only what stands on its own is taken: a reference would need the part it belongs to
			bool Write(std::wostream& oStream, const std::wstring& sRoot, const std::wstring& sName, const std::string& sXml)
			{
				if (sXml.find("r:embed") != std::string::npos || sXml.find("r:link") != std::string::npos || sXml.find("r:id") != std::string::npos)
					return false;

				XmlUtils::CXmlNode oRoot;
				if (!oRoot.FromXmlStringA(sXml) || oRoot.GetName() != sRoot)
					return false;

				std::vector<XmlUtils::CXmlNode> arChildren;
				oRoot.GetChilds(arChildren);

				if (arChildren.empty())
					return true; // no formats of its own
				oStream << L"<" << sName << L">";
				for (XmlUtils::CXmlNode& oChild : arChildren)
					oStream << oChild.GetXml();
				oStream << L"</" << sName << L">";
				return true;
			}
		}

		_UINT32 Checksum(const std::string& sData)
		{
			static const std::array<_UINT32, 256> arTable = []
			{
				std::array<_UINT32, 256> arValues;
				for (_UINT32 i = 0; i < 256; ++i)
				{
					_UINT32 nValue = i << 24;
					for (int nBit = 0; nBit < 8; ++nBit)
						nValue = nValue & 0x80000000 ? (nValue << 1) ^ 0xAF : nValue << 1;
					arValues[i] = nValue & 0xFFFF;
				}
				return arValues;
			}();

			_UINT32 nSum = 0;
			for (char nChar : sData)
				nSum = (nSum << 8) ^ arTable[(nSum >> 24) ^ (unsigned char)nChar];
			return nSum;
		}

		std::string LineData(const BaseObjectPtr& pLineFormat)
		{
			std::string sData;
			if (LineFormat* pLine = dynamic_cast<LineFormat*>(pLineFormat.get()))
			{
				Add8(sData, (_UINT16)pLine->icv);
				Add8(sData, pLine->lns == 5 ? 0xFF : pLine->lns);
				Add8(sData, pLine->we + 1);
				Add8(sData, pLine->fAuto ? 1 : 0);
				Add32(sData, pLine->rgb.ToRGB());
			}
			return sData;
		}

		std::string AreaData(const BaseObjectPtr& pAreaFormat, const BaseObjectPtr& pFill)
		{
			std::string sData;

			AreaFormat* pArea = dynamic_cast<AreaFormat*>(pAreaFormat.get());
			if (!pArea || pArea->fAuto) return sData;

			if (const GelFrame* pGelFrame = GetFill(pFill))
			{
				AddFill(sData, *pGelFrame);
				return sData;
			}
			Add32(sData, pArea->rgbFore.ToRGB());
			Add32(sData, pArea->rgbBack.ToRGB());
			Add8(sData, pArea->fls);
			return sData;
		}

		std::string MarkerData(const BaseObjectPtr& pMarkerFormat, const BaseObjectPtr& pAreaFormat, const BaseObjectPtr& pFill)
		{
			AreaFormat*		pArea	= dynamic_cast<AreaFormat*>(pAreaFormat.get());
			MarkerFormat*	pMarker	= dynamic_cast<MarkerFormat*>(pMarkerFormat.get());

			if (!pArea || pArea->fAuto || !pMarker || GetFill(pFill))
				return AreaData(pAreaFormat, pFill);

			std::string sData;
			Add32(sData, pMarker->rgbBack.ToRGB());
			Add32(sData, pMarker->rgbFore.ToRGB());
			Add8(sData, pArea->fls);
			return sData;
		}

		std::string TextData(const BaseObjectPtr& pText, const BaseObjectPtr& pFont, bool bAligned)
		{
			std::string sData;

			Text* pTextRecord	= dynamic_cast<Text*>(pText.get());
			Font* pFontRecord	= dynamic_cast<Font*>(pFont.get());
			if (!pTextRecord || !pFontRecord) return sData;

			AddFont(sData, *pFontRecord, pTextRecord->rgbText.ToRGB());
			Add32(sData, pTextRecord->wBkgMode);
			Add8(sData, pTextRecord->trot == 0xFF && !bAligned ? 0 : pTextRecord->trot);
			Add32(sData, bAligned ? pTextRecord->at : 0);
			Add32(sData, bAligned ? pTextRecord->vat : 0);
			Add8(sData, pTextRecord->iReadingOrder);
			return sData;
		}

		std::string TickData(const BaseObjectPtr& pTick, const BaseObjectPtr& pFont, bool bCategories)
		{
			std::string sData;

			Tick* pTickRecord	= dynamic_cast<Tick*>(pTick.get());
			Font* pFontRecord	= dynamic_cast<Font*>(pFont.get());
			if (!pTickRecord || !pFontRecord) return sData;

			AddFont(sData, *pFontRecord, pTickRecord->rgb.ToRGB());
			Add32(sData, pTickRecord->wBkgMode);
			Add8(sData, pTickRecord->trot);
			Add32(sData, bCategories ? 2 : 0);
			Add32(sData, 0);
			Add8(sData, pTickRecord->iReadingOrder);
			return sData;
		}

		std::string RichTextData(const BaseObjectPtr& pText, const BaseObjectPtr& pFont, const std::wstring& sText,
			const std::vector<Run>& arRuns, bool bChartTitle)
		{
			std::string sData;

			Text* pTextRecord	= dynamic_cast<Text*>(pText.get());
			Font* pFontRecord	= dynamic_cast<Font*>(pFont.get());
			if (!pTextRecord || !pFontRecord) return sData;

			AddFont(sData, *pFontRecord, pTextRecord->rgbText.ToRGB());
			Add32(sData, pTextRecord->wBkgMode);
			Add16(sData, (pTextRecord->trot << 3) | (bChartTitle ? 0 : 0x1000));
			Add8(sData, 0x90);
			Add8(sData, 0);
			Add8(sData, 7);
			Add8(sData, 0);
			AddText(sData, sText);

			for (const Run& oRun : arRuns)
			{
				if (Font* pRunFont = dynamic_cast<Font*>(oRun.font.get()))
				{
					Add16(sData, oRun.position);
					AddFont(sData, *pRunFont, pRunFont->GetPaletteColor());
				}
			}
			return sData;
		}

		bool WriteShape(std::wostream& oStream, const std::vector<BaseObjectPtr>& arShapeProps, _UINT16 nContext, const std::string& sData)
		{
			for (const BaseObjectPtr& pItem : arShapeProps)
			{
				SHAPEPROPS*			pProps	= dynamic_cast<SHAPEPROPS*>(pItem.get());
				ShapePropsStream*	pStream	= pProps ? dynamic_cast<ShapePropsStream*>(pProps->m_ShapePropsStream.get()) : NULL;

				if (!pStream || pStream->wObjContext != nContext) continue;

				if (!pStream->complete_ || pStream->dwChecksum != Checksum(sData)) return false;
				return pStream->xml_.empty() || Write(oStream, L"a:spPr", L"c:spPr", pStream->xml_);
			}
			return false;
		}

		bool HasRichText(const BaseObjectPtr& pTextProps)
		{
			TEXTPROPS* pProps = dynamic_cast<TEXTPROPS*>(pTextProps.get());
			return pProps && dynamic_cast<RichTextStream*>(pProps->m_Stream.get());
		}

		void WriteShadow(std::wostream& oStream)
		{
			oStream << L"<a:effectLst><a:outerShdw dist=\"35921\" dir=\"2700000\" algn=\"br\"><a:srgbClr val=\"000000\"/></a:outerShdw></a:effectLst>";
		}
		bool WriteShapePackage(std::wostream& oStream, const std::string& sPackage)
		{
			COfficeUtils	oUtils(NULL);
			BYTE*			pData = NULL;
			ULONG			nSize = 0;

			std::string sSource(sPackage);
			if (sSource.empty() || S_OK != oUtils.LoadFileFromArchive((BYTE*)&sSource[0], (ULONG)sSource.size(), L"chartLegacyPb.xml", &pData, nSize) || !pData)
				return false;

			const std::string sXml((char*)pData, nSize);
			delete[] pData;
			return Write(oStream, L"a:spPr", L"c:spPr", sXml);
		}
		bool WriteText(std::wostream& oStream, const BaseObjectPtr& pTextProps, const std::string& sData)
		{
			TEXTPROPS* pProps = dynamic_cast<TEXTPROPS*>(pTextProps.get());
			if (!pProps || !pProps->m_bComplete || sData.empty()) return false;

			if (TextPropsStream* pStream = dynamic_cast<TextPropsStream*>(pProps->m_Stream.get()))
			{
				if (pStream->dwChecksum != Checksum(sData)) return false;
				return pProps->m_sXml.empty() || Write(oStream, L"a:txPr", L"c:txPr", pProps->m_sXml);
			}
			return false;
		}

		bool WriteRichText(std::wostream& oStream, const BaseObjectPtr& pTextProps, const std::string& sData, const std::wstring& sText)
		{
			TEXTPROPS*		pProps	= dynamic_cast<TEXTPROPS*>(pTextProps.get());
			RichTextStream*	pStream	= pProps ? dynamic_cast<RichTextStream*>(pProps->m_Stream.get()) : NULL;

			if (!pStream || !pProps->m_bComplete || pStream->dwCheckSum != Checksum(sData)) return false;

			std::string sXml = pProps->m_sXml;
			return FillText(sXml, sText) && Write(oStream, L"a:richFrt", L"c:rich", sXml);
		}
	}
}
