// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include "core/drums/DrumKit.h"
#include "widgets/shell/UiContext.h"
#include "widgets/keys/HeldKey.h"
#include "models/drums/PadStrokes.hpp"

// The keys of a drum as sixteen pads, C1 at the lower left as on a drum machine: the name of each stroke and, on a small head,
// the ring where it lands. A pad is played by a click, the louder the lower it is taken, and lights up when it is struck, by whatever plays the drum. A
// double-click on a name changes it, a right click too.
class PadGrid final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	PadGrid(UiContext &context, int module);
	~PadGrid() override;

	std::function<void(int pad)> onPress;
	std::function<bool()> isHeard = [] { return true; }; // whether a click plays the pad, or only takes it
	void choose(int pad);
	void sound(int pad); // one short stroke, as a click in its middle
	const instrument::DrumKit &getKit() const { return kit; }
	int getChosen() const { return chosen; }
	float glowOf(int pad) const { return glow[static_cast<std::size_t>(pad)]; }
	juce::Rectangle<float> padBounds(int pad) const;

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;
	void refresh(double elapsedSeconds);
	void rename(int pad); // writes on the pad itself
	juce::TextEditor *getNaming() const { return naming.get(); }

private:
	void frame(double elapsedSeconds) override { refresh(elapsedSeconds); }
	void paintPad(juce::Graphics &g, int pad) const;
	int padAt(juce::Point<float> position) const;
	static constexpr int SIDE = 4;

	UiContext &ui;
	const int module;
	const instrument::DrumKit kit;
	std::array<float, static_cast<std::size_t>(instrument::DRUM_PADS)> glow{};
	instrument::PadStrokes seen; // those played before this view opened light nothing
	unsigned long long drawn = 0;
	int chosen = -1;
	HeldKey hand;
	std::unique_ptr<juce::TextEditor> naming;
	juce::Rectangle<float> nameBounds(int pad) const;
	void endNaming(int pad, bool kept);
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PadGrid)
};
