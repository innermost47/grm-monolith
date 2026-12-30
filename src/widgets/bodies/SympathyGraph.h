// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "widgets/shell/UiContext.h"

// What each body gives the others: a thread between two modules, thicker as they are tied. Pulling a thread ties or frees them.
class SympathyGraph final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit SympathyGraph(UiContext &context);
	~SympathyGraph() override;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;

	juce::Point<float> labelAt(int from, int to) const; // where a thread is held
	juce::Rectangle<float> inputBadge() const;

private:
	struct Thread
	{
		int from, to;
		juce::String id;
		juce::RangedAudioParameter *parameter;
		float shown = -1.0f;
	};
	void frame(double elapsedSeconds) override;
	juce::Rectangle<float> sheet() const { return getLocalBounds().toFloat().withTrimmedTop(TITLE); }
	float node() const; // px, the radius of a module
	juce::Point<float> centreOf(int module) const;
	int threadAt(juce::Point<float> position) const;

	static constexpr float TITLE = 38.0f; // px
	UiContext &ui;
	unsigned labels = 0;
	std::vector<Thread> threads;
	juce::ComboBox group;
	void connect(int source);
	int input = -1;
	int hovered = -1, pulled = -1;
	float from = 0.0f;
};
