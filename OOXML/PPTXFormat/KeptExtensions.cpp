/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#include "KeptExtensions.h"
#include "KeptObject.h"
#include "KeptParts.h"
#include "../Common/ReadPart.h"

namespace PPTX
{
	namespace
	{
		const std::wstring c_sControlStart = L"<w:kept ";
		const std::wstring c_sShapeStart = L"<w:shape ";
		const wchar_t* const c_arShapeAttributes[] = {L"normalEastAsianFlow", L"fPublished"};
		// The first element with this name in oParent or in its shape
		bool FindControl(XmlUtils::CXmlNode& oParent, XmlUtils::CXmlNode& oControl, bool bShape)
		{
			if (oParent.GetNode(L"w:control", oControl))
				return true;
			std::vector<XmlUtils::CXmlNode> arChildren;
			if (!bShape || !oParent.GetNodes(L"*", arChildren))
				return false;
			for (XmlUtils::CXmlNode& oChild : arChildren)
			{
				if (FindControl(oChild, oControl, false))
					return true;
			}
			return false;
		}
		std::wstring GetValue(const std::wstring& sXml, const std::wstring& sAttribute)
		{
			const std::wstring sStart = L" " + sAttribute + L"=\"";
			const size_t nPos = sXml.find(sStart);
			if (std::wstring::npos == nPos)
				return L"";
			const size_t nValue = nPos + sStart.length();
			return sXml.substr(nValue, sXml.find(L'"', nValue) - nValue);
		}
	}

	void CKeptExtensions::AddControl(XmlUtils::CXmlNode& oObject)
	{
		XmlUtils::CXmlNode oControl;
		if (!FindControl(oObject, oControl, true))
			return;

		std::wstring sId = oControl.GetAttribute(L"r:id");
		if (sId.empty())
			sId = oControl.GetAttribute(L"relationships:id");
		if (sId.empty())
			return;

		std::wstring sItem = c_sControlStart + L"r:id=\"" + XmlUtils::EncodeXmlString(sId) + L"\" w:name=\"" + XmlUtils::EncodeXmlString(oControl.GetAttribute(L"w:name")) + L"\"";
		if (L"object" == XmlUtils::GetNameNoNS(oObject.GetName()))
		{
			sItem += L" w:object=\"1\"";
			for (const wchar_t* sName : {L"w:dxaOrig", L"w:dyaOrig"})
			{
				const int nValue = oObject.ReadAttributeInt(sName);
				if (nValue > 0)
					sItem += std::wstring(L" ") + sName + L"=\"" + std::to_wstring(nValue) + L"\"";
			}
		}
		Add(sItem + L"/>");
	}
	std::wstring CKeptExtensions::GetControl(const std::wstring& sShape) const
	{
		for (const std::wstring& sItem : m_arItems)
		{
			const size_t nShape = sShape.find(L"<v:shape ");
			if (0 != sItem.find(c_sControlStart) || std::wstring::npos == nShape)
				continue;

			const std::wstring sElement = GetValue(sItem, L"w:object").empty() ? L"w:pict" : L"w:object";
			std::wstring sXml = L"<" + sElement;
			for (const wchar_t* sName : {L"w:dxaOrig", L"w:dyaOrig"})
			{
				const std::wstring sValue = GetValue(sItem, sName);
				if (!sValue.empty())
					sXml += std::wstring(L" ") + sName + L"=\"" + sValue + L"\"";
			}
			return sXml + L">" + sShape + L"<w:control r:id=\"" + GetValue(sItem, L"r:id") + L"\" w:name=\"" + GetValue(sItem, L"w:name")
				+ L"\" w:shapeid=\"" + GetValue(sShape.substr(nShape), L"id") + L"\"/></" + sElement + L">";
		}
		return L"";
	}

	void CKeptExtensions::AddShapeAttributes(XmlUtils::CXmlNode& oShape)
	{
		for (const wchar_t* sName : c_arShapeAttributes)
		{
			const std::wstring sValue = oShape.GetAttribute(sName);
			if (!sValue.empty())
				Add(c_sShapeStart + sName + L"=\"" + XmlUtils::EncodeXmlString(sValue) + L"\"/>");
		}
	}
	void CKeptExtensions::AddShapeAttributes(XmlUtils::CXmlLiteReader& oShape)
	{
		for (const wchar_t* sName : c_arShapeAttributes)
		{
			const std::wstring sValue = OOX::ReadAttribute(oShape, sName);
			if (!sValue.empty())
				Add(c_sShapeStart + sName + L"=\"" + XmlUtils::EncodeXmlString(sValue) + L"\"/>");
		}
	}
	void CKeptExtensions::Append(const CKeptExtensions& oOther)
	{
		m_arItems.insert(m_arItems.end(), oOther.m_arItems.begin(), oOther.m_arItems.end());
	}
	std::wstring CKeptExtensions::GetShapeAttribute(const std::wstring& sName) const
	{
		for (const std::wstring& sItem : m_arItems)
		{
			const std::wstring sValue = 0 == sItem.find(c_sShapeStart) ? GetValue(sItem, sName) : L"";
			if (!sValue.empty())
				return sValue;
		}
		return L"";
	}

	void CKeptExtensions::Read(XmlUtils::CXmlNode& oList)
	{
		std::vector<XmlUtils::CXmlNode> arExtensions;
		if (!oList.GetNodes(L"*", arExtensions))
			return;
		for (XmlUtils::CXmlNode& oExtension : arExtensions)
			Add(oExtension.GetXml());
	}
	void CKeptExtensions::Read(XmlUtils::CXmlLiteReader& oList)
	{
		if (oList.IsEmptyNode())
			return;

		const int nDepth = oList.GetDepth();
		while (oList.ReadNextSiblingNode(nDepth))
			Add(oList.GetOuterXml());
	}
	void CKeptExtensions::Add(const std::wstring& sExtension)
	{
		m_arItems.push_back(sExtension);
	}
	void CKeptExtensions::Store(NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer) const
	{
		// One that can't be kept is an empty string: it doesn't take the others with it
		pWriter->WriteULONG((ULONG)m_arItems.size());
		for (const std::wstring& sItem : m_arItems)
			pWriter->WriteString(CKeptObject::StoreXml(sItem, pContainer, pWriter));
	}
	void CKeptExtensions::Restore(NSBinPptxRW::CBinaryFileReader* pReader)
	{
		m_arItems.clear();
		for (ULONG nCount = pReader->GetULong(); nCount > 0 && pReader->GetPos() < pReader->GetSize(); --nCount)
		{
			const std::wstring sItem = CKeptObject::RestoreXml(pReader->GetString2(), pReader);
			if (!sItem.empty())
				m_arItems.push_back(sItem);
		}
	}
	void CKeptExtensions::toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer) const
	{
		if (IsEmpty())
			return;

		pWriter->StartRecord(CKeptParts::c_nRecord);
		Store(pWriter, pContainer);
		pWriter->EndRecord();
	}
	void CKeptExtensions::fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
	{
		const LONG nEnd = pReader->GetPos() + pReader->GetRecordSize() + 4;
		Restore(pReader);
		pReader->Seek(nEnd);
	}
	std::wstring CKeptExtensions::GetXml() const
	{
		std::wstring sXml;
		for (const std::wstring& sItem : m_arItems)
		{
			if (0 != sItem.find(c_sControlStart) && 0 != sItem.find(c_sShapeStart))
				sXml += sItem;
		}
		return sXml;
	}
	std::wstring CKeptExtensions::toXML() const
	{
		const std::wstring sXml = GetXml();
		return sXml.empty() ? L"" : L"<a:extLst xmlns:a=\"http://schemas.openxmlformats.org/drawingml/2006/main\">" + sXml + L"</a:extLst>";
	}

	bool CKeptPicture::IsEmpty() const
	{
		return oExtensions.IsEmpty() && sCompression.empty() && sResolution.empty() && sLink.empty();
	}
	void CKeptPicture::toPPTY(NSBinPptxRW::CBinaryFileWriter* pWriter, const OOX::IFileContainer* pContainer) const
	{
		if (IsEmpty())
			return;

		pWriter->StartRecord(CKeptParts::c_nRecord);
		oExtensions.Store(pWriter, pContainer);
		pWriter->WriteString(sCompression);
		pWriter->WriteString(sResolution);
		pWriter->WriteString(sLink);
		pWriter->EndRecord();
	}
	void CKeptPicture::fromPPTY(NSBinPptxRW::CBinaryFileReader* pReader)
	{
		const LONG nEnd = pReader->GetPos() + pReader->GetRecordSize() + 4;
		oExtensions.Restore(pReader);
		sCompression = pReader->GetString2();
		sResolution  = pReader->GetString2();
		sLink        = pReader->GetString2();
		pReader->Seek(nEnd);
	}
	std::wstring CKeptPicture::GetLink(const std::wstring& sId, const OOX::IFileContainer* pContainer)
	{
		if (!pContainer || pContainer->m_sReadPath.empty())
			return L"";

		// The address as it is in the file: the one of the loaded picture is a path of this computer
		XmlUtils::CXmlLiteReader oReader;
		const OOX::CPath oPart(pContainer->m_sReadPath);
		const std::wstring sRels = oPart.GetDirectory() + L"_rels" + FILE_SEPARATOR_STR + oPart.GetFilename() + L".rels";
		if (!oReader.FromFile(sRels) || !oReader.ReadNextNode() || oReader.IsEmptyNode())
			return L"";

		const int nDepth = oReader.GetDepth();
		while (oReader.ReadNextSiblingNode(nDepth))
		{
			if (sId == OOX::ReadAttribute(oReader, L"Id"))
				return L"External" == OOX::ReadAttribute(oReader, L"TargetMode") ? OOX::ReadAttribute(oReader, L"Target") : L"";
		}
		return L"";
	}
	std::wstring CKeptPicture::AddLink(const std::wstring& sLink, NSBinPptxRW::CBinaryFileReader* pReader)
	{
		if (sLink.empty() || !pReader->m_pRels)
			return L"";
		return L"rId" + std::to_wstring(pReader->m_pRels->WriteRels(L"http://schemas.openxmlformats.org/officeDocument/2006/relationships/image",
			XmlUtils::EncodeXmlString(sLink), L"External"));
	}
} // namespace PPTX
