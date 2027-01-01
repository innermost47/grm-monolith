// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace ui
{
	// The colours of a skin, by their role in the first one.
	struct Palette
	{
		std::uint32_t obsidian = 0xff15110D;
		std::uint32_t charcoalDark = 0xff1A1510;
		std::uint32_t charcoal = 0xff241D17;
		std::uint32_t charcoalLight = 0xff352C24;
		std::uint32_t warmWhite = 0xffEDE8E0;
		std::uint32_t mediumGrey = 0xffB0A79B;
		std::uint32_t darkGrey = 0xff5A4F45;
		std::uint32_t steelGrey = 0xffA89E92;
		std::uint32_t coolGrey = 0xff8E8980;
		std::uint32_t terracotta = 0xffC96F4F;
		std::uint32_t terracottaLight = 0xffD98767;
		std::uint32_t terracottaPale = 0xffE39A7C;
		std::uint32_t terracottaDark = 0xff8F4C35;
		std::uint32_t sageGreen = 0xff8DB283;
		std::uint32_t amber = 0xffE0A860;
		std::uint32_t amberWarm = 0xffDFA35E;
		std::uint32_t gold = 0xffD9A54E;
		std::uint32_t goldLight = 0xffF0D08A; // the playing scene's fill, bordered in gold
		std::uint32_t mauve = 0xff9C86B8;
		std::uint32_t teal = 0xff79A9AA;
		std::uint32_t cyan = 0xff8FBFC0;
		std::uint32_t emerald = 0xff8DB283;
		std::uint32_t slateBlue = 0xff7F8F98;
		std::uint32_t indigo = 0xff7C7AA6;
		std::uint32_t rose = 0xffC98298;
		std::uint32_t lime = 0xffA3B56A;
		std::uint32_t mutedSteel = 0xff857C71;
		std::uint32_t mossGreen = 0xff8A8A5E;
		std::uint32_t deepSlate = 0xff3A332B;
		std::uint32_t ember = 0xffEC4F3A; // what is missing and has to be seen, over the ink of any module
		std::uint32_t sharpened = 0xffFF9A3C; // a note above equal temperament
		std::uint32_t flattened = 0xff4C7DF2; // and one below it
	};
}
