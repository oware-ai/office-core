/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

namespace DocFileFormat
{
	// The definition (v:shapetype) of a preset shape by its number (MSOSPT), nullptr if it has none: rectangle, rounded
	// rectangle, ellipse and line are elements of their own. Word knows a definition by comparing it with its own, and
	// takes one which differs in any detail for one more shape in the document.
	const wchar_t* GetShapeTypeDefinition(unsigned int code);
}
