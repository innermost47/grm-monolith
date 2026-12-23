// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <JuceHeader.h>

// The upper edge of what can be made taller, a panel under a view or a curve under its notes: pulled, it shares the height again.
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
	float height(const juce::MouseEvent &e) const; // px, in the window: this moves with the edge, and so may its parent
	float taken = 0.0f;
};
