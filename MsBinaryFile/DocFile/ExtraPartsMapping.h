/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include "ConversionContext.h"

namespace DocFileFormat
{
	// Writes the parts of a document that newer versions of Word keep in files of the old format as they are:
	// the theme, the custom XML data and the settings for web pages
	class ExtraPartsMapping
	{
	public:
		explicit ExtraPartsMapping( ConversionContext* pContext ) : m_pContext( pContext ) {}

		void Write();

	private:
		void WriteTheme();
		void WriteCustomXml();
		void WriteWebSettings();

		// The divisions of a web page (PGPArray), an empty text if the document has none
		std::wstring GetDivisions() const;

		ConversionContext* m_pContext;
	};
}
