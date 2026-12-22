// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include <functional>
#include "../models/ui.hpp"

// One octave of keys, each with the stroke it plays on the chosen drum. A key lights up when it is struck.
class DrumKeyboard final : public juce::Component
{
public:
	// strokes: those received since the last call, one bit per key. Read at every refresh of the screen.
	explicit DrumKeyboard(std::function<unsigned()> strokes);
	void refresh(double seconds);
	float glowOf(int semitone) const { return glow[static_cast<std::size_t>(semitone)]; }
	void setDrum(int id, bool strokes);
	void paint(juce::Graphics &) override;

private:
	void paintKey(juce::Graphics &, juce::Rectangle<float> area, int semitone, bool black) const;
	const ui::Palette &palette = ui::palette();
	const ui::Typography type;
	const ui::Spacing space;
	const ui::Borders borders;
	static constexpr int KEYS = 12;
	const std::function<unsigned()> takeStrokes;
	std::array<float, KEYS> glow{};
	double lastRefresh = 0.0;
	int drum = 0;
	bool plays = false;
	juce::VBlankAttachment vblankAttachment;
};
