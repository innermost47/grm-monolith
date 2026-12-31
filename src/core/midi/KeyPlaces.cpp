// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/KeyPlaces.h"
#include <algorithm>
#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
#endif

namespace instrument
{
	namespace
	{
		// In the order of the places: the notes from C, then the four that change octave and strength.
		constexpr const char *PRINTED[] = {"AWSEDFTGYHUJKOLP;'ZXCV", "QZSEDFTGYHUJKOLPM\xc3\xb9WXCV", "AWSEDFTGZHUJKOLP\xc3\xb6\xc3\xa4YXCV"};

#if JUCE_WINDOWS
		constexpr std::array<UINT, KeyPlaces::COUNT> SCAN_CODES{0x1e, 0x11, 0x1f, 0x12, 0x20, 0x21, 0x14, 0x22, 0x15, 0x23, 0x16, 0x24, 0x25, 0x18, 0x26, 0x19, 0x27, 0x28, 0x2c, 0x2d, 0x2e, 0x2f};
#endif

		juce::String asPrinted(KeyLayout layout)
		{
			return juce::String(juce::CharPointer_UTF8(PRINTED[std::max(0, static_cast<int>(layout) - 1)]));
		}
	}

	KeyPlaces::KeyPlaces(KeyLayout layout)
	{
		const auto printed = asPrinted(layout);
		for (int i = 0; i < COUNT; ++i)
			letters[static_cast<std::size_t>(i)] = printed[i];
#if JUCE_WINDOWS
		if (layout != KeyLayout::System)
			return;
		for (std::size_t i = 0; i < letters.size(); ++i)
			if (const auto letter = MapVirtualKeyW(MapVirtualKeyW(SCAN_CODES[i], MAPVK_VSC_TO_VK), MAPVK_VK_TO_CHAR) & 0x7fffu; letter != 0)
				letters[i] = static_cast<juce::juce_wchar>(letter);
#endif
	}

	int KeyPlaces::placeOf(int keyCode) const
	{
		const auto large = [](juce::juce_wchar letter) { return juce::CharacterFunctions::toUpperCase(letter); };
		const auto found = std::find_if(letters.begin(), letters.end(), [&](juce::juce_wchar one) { return large(one) == large(static_cast<juce::juce_wchar>(keyCode)); });
		return found == letters.end() ? -1 : static_cast<int>(found - letters.begin());
	}
}
