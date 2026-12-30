// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/FrameClock.h"
#include "widgets/shell/UiContext.h"
#include "core/feel/FeelReading.h"
#include "style/Inlay.h"

// The ornament of a module, cut by the modes of its own body (OrnamentFigure): Feel wakes its pieces as the energy rises, and their
// hearts with what is stored. Asleep, it is dark wood.
class FeelOrnament final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	using Cut = Inlay::Cut;
	FeelOrnament(UiContext &context, int module, const Cut &cut);
	~FeelOrnament() override;

	void setCut(const Cut &wanted);
	void turnTo(double share); // of a turn: it goes there by the shortest way
	float energy() const { return awake; } // 0 to 1, as they are drawn
	float stored() const { return warm; }
	double turned() const { return angle; } // of a turn
	int branches() const { return figure.branches(); }
	void paint(juce::Graphics &g) override;

private:
	void frame(double elapsedSeconds) override;
	void refresh();
	void shape();

	UiContext &ui;
	const instrument::FeelReading feel;
	Cut cut;
	const int module;
	instrument::light::OrnamentFigure figure;
	std::array<float, instrument::light::PITCHES> body{}; // that the figure was cut from
	Inlay inlay;
	Inlay::Matter made;
	juce::Rectangle<int> place;
	float scale = 0.0f, awake = 0.0f, warm = 0.0f;
	double angle = 0.0, wanted = 0.0; // of a turn
	double since = 0.0; // it was last cut
	unsigned solved = 0;
	bool stale = true;
};
