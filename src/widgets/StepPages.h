// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "IconButton.h"
#include "UiContext.h"

// The pages of steps of the edited pattern: one each bar, more when a bar has many steps. The one shown is lit, the one that
// plays has a rim; the last button adds one, a right click repeats or removes one. The pages follow the playhead, or not, and so do the phrases.
class StepPages final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit StepPages(UiContext &context);
	~StepPages() override;

	int first() const { return firstStep; }		// of the page shown
	int end() const { return grid.pageEnd(firstStep); }
	int width() const;							// px it needs
	void showStep(int step);					// the page that holds it
	std::function<void()> onChange;				// another page, or other pages

	juce::Rectangle<float> pageBounds(int page) const;
	juce::Rectangle<float> addBounds() const { return pageBounds(count()); }
	int count() const;
	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;

private:
	void frame(double elapsedSeconds) override;
	int startOf(int page) const;
	int pageOf(int step) const;
	int pageAt(juce::Point<float> position) const; // count(): the one that adds; -1: none
	void showMenu(int page);
	void edit(const std::function<int()> &change); // which bar to show then
	juce::Rectangle<float> cells() const;

	UiContext &ui;
	instrument::SequencerData &data;
	IconButton follow;
	instrument::SequencerGrid grid{};
	int firstStep = 0, playing = -1, pattern = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StepPages)
};
