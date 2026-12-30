// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/recording/TakeSession.h"
#include "widgets/recording/TakeInk.h"

// The take under the hand, both sides of it. A drag chooses a stretch; its edges and the ends of the fades are pulled; a click puts the
// playhead there; a double click chooses a clip, or brings back what was cut out. The wheel goes along, with Ctrl it comes closer.
class TakeCanvas final : public juce::Component, public juce::SettableTooltipClient
{
public:
	explicit TakeCanvas(instrument::TakeSession &session);

	void refresh() { repaint(); }
	void follow(); // the playhead, and what is still being read
	bool isHeld() const { return hand != Hand::None; }
	void cancel(); // Escape, while a hand is on it: as it was

	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;
	void mouseMagnify(const juce::MouseEvent &e, float scale) override;

	static constexpr int RULER = 24; // px

private:
	enum class Hand { None, Stretch, Left, Right, FadeIn, FadeOut };
	Hand under(juce::Point<float> at) const;
	TakeInk::Frames frames() const;
	juce::Rectangle<float> lane(int channel) const;
	float fadeX(bool in) const; // where its handle stands
	std::int64_t at(float x) const; // a frame of the take, on a bar when it is near one
	std::int64_t fadeLimit() const;
	void drawRuler(juce::Graphics &g, const TakeInk::Frames &to) const;
	void drawMarks(juce::Graphics &g, const TakeInk::Frames &to) const;
	void drawFades(juce::Graphics &g, const TakeInk::Frames &to) const;
	void drawChosen(juce::Graphics &g, const TakeInk::Frames &to) const;
	juce::String told(std::int64_t frames) const; // how long

	instrument::TakeSession &take;
	Hand hand = Hand::None;
	std::int64_t anchor = 0, read = 0;
	bool moved = false;
	std::optional<std::pair<std::int64_t, std::int64_t>> before; // chosen, when the hand came
	int drawn = -1; // px, the playhead
};
