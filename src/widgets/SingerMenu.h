// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "BuilderMenu.h"
#include "../core/VocalConstants.hpp"

// Whose vocal tract the module is: choosing a singer also gives the tract their length.
class SingerMenu final : public BuilderMenu
{
public:
	SingerMenu(juce::AudioProcessorValueTreeState &state, const juce::String &prefix)
		: BuilderMenu(state, prefix, instrument::vocal::SINGER_ID, true)
	{
		setTooltip("The formants of a man, a woman or a child. The note stays the one you play.");
	}

private:
	void build(int singer) override { knobs.set("size", instrument::vocal::TRACT_LENGTHS[singer]); }
};
