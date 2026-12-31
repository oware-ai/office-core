/*
 * Copyright (C) Ascensio System SIA, 2009-2026
 *
 * This program is a free software product. You can redistribute it and/or
 * modify it under the terms of the GNU Affero General Public License (AGPL)
 * version 3 as published by the Free Software Foundation, together with the
 * additional terms provided in the LICENSE file.
 *
 * This program is distributed WITHOUT ANY WARRANTY; without even the implied
 * warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. For
 * details, see the GNU AGPL at: https://www.gnu.org/licenses/agpl-3.0.html
 *
 * You can contact Ascensio System SIA by email at info@onlyoffice.com
 * or by postal mail at 20A-6 Ernesta Birznieka-Upisha Street, Riga,
 * LV-1050, Latvia, European Union.
 *
 * The interactive user interfaces in modified versions of the Program
 * are required to display Appropriate Legal Notices in accordance with
 * Section 5 of the GNU AGPL version 3.
 *
 * No trademark rights are granted under this License.
 *
 * All non-code elements of the Product, including illustrations,
 * icon sets, and technical writing content, are licensed under the
 * Creative Commons Attribution-ShareAlike 4.0 International License:
 * https://creativecommons.org/licenses/by-sa/4.0/legalcode
 *
 * This license applies only to such non-code elements and does not
 * modify or replace the licensing terms applicable to the Program's
 * source code, which remains licensed under the GNU Affero General
 * Public License v3.
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */

/*
 * SPDX-FileCopyrightText: Euro-Office contributors
 * Modified by Euro-Office contributors, see MODIFICATIONS.txt
 */

#include "SrgbClr.h"
#include "../../../Common/ReadPart.h"

#include <algorithm>
#include <cmath>

namespace PPTX
{
	namespace Logic
	{		
		OOX::EElementType SrgbClr::getType() const
		{
			return OOX::et_a_srgbClr;
		}
		void SrgbClr::ReadAttributes(XmlUtils::CXmlLiteReader& oReader)
		{
			std::wstring val;

			WritingElement_ReadAttributes_Start_No_NS( oReader )
				WritingElement_ReadAttributes_Read_if ( oReader, _T("val"), val)
			WritingElement_ReadAttributes_End_No_NS( oReader )

			if (6 == val.length())
			{
				red		= HexString2Int(val.substr(0, 2));
				green	= HexString2Int(val.substr(2, 2));
				blue	= HexString2Int(val.substr(4, 2));
			}

		}
		void SrgbClr::fromXML(XmlUtils::CXmlLiteReader& oReader)
		{
			ReadAttributes( oReader );

			if ( oReader.IsEmptyNode() )
				return;

			int nCurDepth = oReader.GetDepth();
			while( oReader.ReadNextSiblingNode( nCurDepth ) )
			{
				std::wstring strName = oReader.GetName();

				ColorModifier m;
				Modifiers.push_back(m);
				Modifiers.back().fromXML(oReader);
			}
		}
		void SrgbClr::fromXML(XmlUtils::CXmlNode& node)
		{
			std::wstring val = node.GetAttribute(_T("val"));

			if (6 == val.length())
			{
				red		= HexString2Int(val.substr(0, 2));
				green	= HexString2Int(val.substr(2, 2));
				blue	= HexString2Int(val.substr(4, 2));
			}

			Modifiers.clear();
			XmlMacroLoadArray(node, _T("*"), Modifiers, ColorModifier);
		}
		// In 1/1000 percent, or with a percent sign in strict files
		static unsigned char GetScRgb(const std::wstring& value)
		{
			const double part = XmlUtils::GetDouble(value) / (std::wstring::npos == value.find(L'%') ? 100000.0 : 100.0);
			return (unsigned char)(255 * SrgbClr().scRGB_to_sRGB(part) + 0.5);
		}
		void SrgbClr::fromXMLScRgb(XmlUtils::CXmlLiteReader& oReader)
		{
			red		= GetScRgb(OOX::ReadAttribute(oReader, L"r"));
			green	= GetScRgb(OOX::ReadAttribute(oReader, L"g"));
			blue	= GetScRgb(OOX::ReadAttribute(oReader, L"b"));

			Modifiers.clear();
			fromXML(oReader); // it has no val, so only the modifiers
		}
		void SrgbClr::fromXMLScRgb(XmlUtils::CXmlNode& node)
		{
			red		= GetScRgb(node.GetAttribute(L"r"));
			green	= GetScRgb(node.GetAttribute(L"g"));
			blue	= GetScRgb(node.GetAttribute(L"b"));

			Modifiers.clear();
			XmlMacroLoadArray(node, _T("*"), Modifiers, ColorModifier);
		}
		// Hue in 1/60000 degree, the others in 1/1000 percent
		void SrgbClr::SetHsl(const std::wstring& sHue, const std::wstring& sSaturation, const std::wstring& sLuminance)
		{
			const auto getPart = [](const std::wstring& sValue)
			{
				const double part = XmlUtils::GetDouble(sValue) / (std::wstring::npos == sValue.find(L'%') ? 100000.0 : 100.0);
				return (std::min)(1.0, (std::max)(0.0, part));
			};
			const double hue = fmod(fmod(XmlUtils::GetDouble(sHue) / 60000.0, 360.0) + 360.0, 360.0) / 30.0;
			const double saturation = getPart(sSaturation), luminance = getPart(sLuminance);
			const double range = saturation * (std::min)(luminance, 1 - luminance);
			const auto getColor = [&](double n)
			{
				const double k = fmod(n + hue, 12.0);
				const double value = luminance - range * (std::max)(-1.0, (std::min)((std::min)(k - 3, 9 - k), 1.0));
				return (unsigned char)(255 * value + 0.5);
			};
			red		= getColor(0);
			green	= getColor(8);
			blue	= getColor(4);
		}
		void SrgbClr::fromXMLHsl(XmlUtils::CXmlLiteReader& oReader)
		{
			SetHsl(OOX::ReadAttribute(oReader, L"hue"), OOX::ReadAttribute(oReader, L"sat"), OOX::ReadAttribute(oReader, L"lum"));

			Modifiers.clear();
			fromXML(oReader); // it has no val, so only the modifiers
		}
		void SrgbClr::fromXMLHsl(XmlUtils::CXmlNode& node)
		{
			SetHsl(node.GetAttribute(L"hue"), node.GetAttribute(L"sat"), node.GetAttribute(L"lum"));

			Modifiers.clear();
			XmlMacroLoadArray(node, _T("*"), Modifiers, ColorModifier);
		}
		std::wstring SrgbClr::toXML() const
		{
			std::wstringstream sstream;
			sstream << boost::wformat( L"%02X%02X%02X" ) % red % green % blue;

			XmlUtils::CAttribute oAttr;
			oAttr.Write(_T("val"), sstream.str());

			XmlUtils::CNodeValue oValue;
			oValue.WriteArray(Modifiers);

			return XmlUtils::CreateNode(_T("a:srgbClr"), oAttr, oValue);
		}
		void SrgbClr::toXmlWriter(NSBinPptxRW::CXmlWriter* pWriter) const
		{
			std::wstring sNodeNamespace;
			std::wstring sAttrNamespace;
			if (XMLWRITER_DOC_TYPE_WORDART == pWriter->m_lDocType)
			{
				sNodeNamespace = _T("w14:");
				sAttrNamespace = sNodeNamespace;
			}
			else
				sNodeNamespace = _T("a:");

			pWriter->StartNode(sNodeNamespace + _T("srgbClr"));

			std::wstringstream sstream;
			sstream << boost::wformat( L"%02X%02X%02X" ) % red % green % blue;

			pWriter->StartAttributes();
			pWriter->WriteAttribute(sAttrNamespace + _T("val"), sstream.str());
			pWriter->EndAttributes();

			size_t nCount = Modifiers.size();
			for (size_t i = 0; i < nCount; ++i)
				Modifiers[i].toXmlWriter(pWriter);

			pWriter->EndNode(sNodeNamespace + _T("srgbClr"));
		}
		void SrgbClr::toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter) const
		{
			pWriter->StartRecord(COLOR_TYPE_SRGB);

			pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeStart);
			pWriter->WriteBYTE(0); pWriter->WriteBYTE(red);
			pWriter->WriteBYTE(1); pWriter->WriteBYTE(green);
			pWriter->WriteBYTE(2); pWriter->WriteBYTE(blue);
			pWriter->WriteBYTE(NSBinPptxRW::g_nodeAttributeEnd);

			ULONG len = (ULONG)Modifiers.size();
			if (len != 0)
			{
				pWriter->StartRecord(0);
				pWriter->WriteULONG(len);

				for (ULONG i = 0; i < len; ++i)
				{
					pWriter->WriteRecord1(1, Modifiers[i]);
				}

				pWriter->EndRecord();
			}

			pWriter->EndRecord();
		}
		double SrgbClr::scRGB_to_sRGB(double value)
		{
			if( value < 0)
				return 0;
			if(value <= 0.0031308)
				return value * 12.92;
			if(value < 1)
				return 1.055 * (pow(value , (1 / 2.4))) - 0.055;
			return 1;
		}
		void SrgbClr::FillParentPointersForChilds(){}
	} // namespace Logic
} // namespace PPTX

