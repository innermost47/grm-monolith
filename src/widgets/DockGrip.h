// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <JuceHeader.h>

// The edge between a view and what is docked under it: pulled, it shares the height again between them.
class DockGrip final : public juce::Component, public juce::SettableTooltipClient
{
public:
	DockGrip();

	std::function<void()> onTake;		   // it comes in the hand
	std::function<void(int)> onPull;	   // px above where it was taken
	std::function<void()> onDoubleClick;

	void paint(juce::Graphics &g) override;
	void mouseEnter(const juce::MouseEvent &) override { repaint(); }
	void mouseExit(const juce::MouseEvent &) override { repaint(); }
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &) override { repaint(); }
	void mouseDoubleClick(const juce::MouseEvent &) override;

private:
	float taken = 0.0f; // px, in the parent: this moves with the edge
};
