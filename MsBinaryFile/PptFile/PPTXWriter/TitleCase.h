/*
 * SPDX-FileCopyrightText: 2026 Euro-Office contributors
 *
 * SPDX-License-Identifier: AGPL-3.0-only
 */
#pragma once

#include <string>
#include <vector>

namespace PPT
{
	// Old presentations have no "all caps": PowerPoint writes the text in capitals. The list of the slide titles
	// in the properties of the document still has the title as it was typed.
	class CTitleCase
	{
	public:
		// Latin, Greek and Cyrillic, independent of the locale
		static wchar_t ToUpper(wchar_t c)
		{
			if ((c >= L'a' && c <= L'z') || (c >= 0xE0 && c <= 0xFE && c != 0xF7) || (c >= 0x3B1 && c <= 0x3CB && c != 0x3C2) || (c >= 0x430 && c <= 0x44F))
				return c - 0x20;
			if (c >= 0x450 && c <= 0x45F)
				return c - 0x50;
			switch (c)
			{
				case 0xFF:  return 0x178;
				case 0x3AC: return 0x386;
				case 0x3AD: return 0x388;
				case 0x3AE: return 0x389;
				case 0x3AF: return 0x38A;
				case 0x3C2: return 0x3A3;
				case 0x3CC: return 0x38C;
				case 0x3CD: return 0x38E;
				case 0x3CE: return 0x38F;
				default: break;
			}
			const bool even = (c >= 0x100 && c <= 0x137 && c != 0x130 && c != 0x131) || (c >= 0x14A && c <= 0x177) || (c >= 0x460 && c <= 0x481) || (c >= 0x48A && c <= 0x4BF);
			const bool odd = (c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E);
			return (even && c % 2 == 1) || (odd && c % 2 == 0) ? c - 1 : c;
		}
		// texts: the title in capitals in pieces. true if they have another case in the list, they get it then
		static bool Restore(const std::vector<std::wstring*>& texts, const std::wstring& title)
		{
			std::wstring all;
			for (const std::wstring* text : texts)
				all += *text;
			while (!all.empty() && (L'\r' == all.back() || L'\n' == all.back()))
				all.pop_back();
			if (all.length() != title.length())
				return false;

			bool changed = false;
			for (size_t i = 0; i < all.length(); ++i)
			{
				if (all[i] == title[i])
					continue;
				if (all[i] < 0x20 && title[i] <= 0x20) // a line break
					continue;
				if (all[i] != ToUpper(title[i]))
					return false;
				changed = true;
			}
			if (!changed)
				return false;
			for (const wchar_t c : all)
			{
				if (c != ToUpper(c)) // not in capitals
					return false;
			}
			size_t position = 0;
			for (std::wstring* text : texts)
			{
				for (wchar_t& c : *text)
				{
					if (position < title.length() && c >= 0x20)
						c = title[position];
					++position;
				}
			}
			return true;
		}
	};
}
