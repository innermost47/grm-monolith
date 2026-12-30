// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "style/MandalaInlay.h"
#include "widgets/feel/FeelPetal.h"
#include "core/modules/PlayerLinks.h"
#include "widgets/knobs/ParamWatch.h"

// Everything Feel hears and does, in one flower: a petal for each module and for each input, whose outline is how they answer and whose
// matter is where they stand now; and round it the line of the bar, that each stroke writes. It moves with the sound and rests with it.
class FeelMandala final : public juce::Component, public juce::TooltipClient, private FrameClock::Listener
{
public:
	explicit FeelMandala(UiContext &context);
	~FeelMandala() override;

	const FeelPetal &petalOfModule(int module) const { return *petals[static_cast<std::size_t>(PETAL_OF_MODULE[module])]; }
	const FeelPetal &petalOfInput(int strip) const { return *petals[static_cast<std::size_t>(PETAL_OF_INPUT[strip])]; }
	const instrument::light::LogosLine &getLine() const { return line; }

	juce::String getTooltip() override;
	bool hitTest(int x, int y) override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	static constexpr int PETALS = MandalaInlay::PETALS;
	// Each stands on the side of its block; the inputs above and below.
	static constexpr int PETAL_OF_MODULE[] = {6, 1, 5, 2}, PETAL_OF_INPUT[] = {7, 0, 4, 3};
	void frame(double elapsedSeconds) override;
	std::optional<double> placeInBar() const;
	juce::Point<float> fromCentre(juce::Point<float> at) const;
	void drawBeads(juce::Graphics &g, int petal) const;
	void drawTies(juce::Graphics &g) const; // the petals of one musician hold each other by the root
	void bead(juce::Graphics &g, juce::Point<float> at, float radius, float alpha, bool ringed) const;

	UiContext &ui;
	ParamWatch ties;
	instrument::Players players;
	std::array<std::unique_ptr<FeelPetal>, PETALS> petals;
	std::array<bool, PETALS> stale{}; // to be drawn again
	instrument::light::LogosLine line;
	MandalaInlay inlay;
	bool turned = true;					   // the line moved
	juce::RectangleList<int> disc;		   // what is drawn again: its corners are over the knobs of its neighbours
};
