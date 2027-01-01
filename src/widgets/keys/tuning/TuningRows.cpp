// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/tuning/TuningRows.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "style/BrushStroke.h"

namespace { constexpr int PILL = 32, GAP = 5; }

void TuningRows::place(juce::Rectangle<int> area, juce::Component &profile, juce::Component &tonic, const std::vector<juce::Component *> &notes)
{
	profile.setBounds(area.removeFromTop(PILL));
	area.removeFromTop(GAP);
	tonic.setBounds(area.removeFromTop(PILL));
	area.removeFromTop(GAP);
	const int count = static_cast<int>(notes.size());
	for (int i = 0; i < count; ++i)
	{
		const int row = count - 1 - i; // the low notes at the bottom
		notes[static_cast<std::size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(area.getX(), area.getY() + area.getHeight() * row / count, area.getRight(), area.getY() + area.getHeight() * (row + 1) / count));
	}
}

void TuningRows::markTonic(juce::Graphics &g, const juce::Component &note, juce::Colour colour, int seed)
{
	const auto row = note.getBounds().toFloat();
	g.setColour(colour);
	g.fillPath(BrushStroke::drop({row.getX() + 5.0f, row.getCentreY() - 6.0f}, 2.8f, seed));
}

juce::String TuningRows::cents(double commas)
{
	const int value = juce::roundToInt(commas * instrument::temperament::COMMA_CENTS);
	return (value > 0 ? "+" : "") + juce::String(value);
}

juce::String TuningRows::tipOf(const juce::String &note) { return note + ", in cents away from equal temperament. A double-click brings it back."; }
