// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <memory>

// A panel over the window, beside what opened it. Nothing is darkened: a click elsewhere, or Escape, closes it. Whoever opens
// it keeps it, so that it goes when they do.
class Popover final : public juce::Component
{
public:
	enum class Side { Under, Above }; // of what opened it, where there is room
	Popover(juce::Component &from, std::unique_ptr<juce::Component> content, Side side = Side::Under); // the content has its size
	void close() { setVisible(false); }

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	bool keyPressed(const juce::KeyPress &key) override;

	static constexpr int PADDING = 14;

private:
	void parentSizeChanged() override;
	juce::Rectangle<int> panel() const;
	juce::Component::SafePointer<juce::Component> origin;
	const std::unique_ptr<juce::Component> held;
	const Side wanted;
};
