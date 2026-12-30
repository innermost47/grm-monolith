// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/strings/StringSetConstants.hpp"
#include "widgets/rolls/NotePreview.h"

// The cycle of a tanpura that plays by itself: a line for each string, a drop where it is plucked. A drop is pulled along the
// line for its moment, up or down for its force; the end of the cycle is pulled for its pace. The drops swell as their string sounds.
class StringsRoll final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	explicit StringsRoll(UiContext &context);
	~StringsRoll() override;
	void show(int module);
	int getModule() const { return module; }

	juce::Point<float> dropAt(int stroke) const;
	float endX() const { return x(length()); }

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override; // as it was measured on a real one

private:
	static constexpr int STRINGS = instrument::courses::TANPURA_COUNT, NONE = -1, END = STRINGS;
	struct Cycle
	{
		std::array<float, STRINGS> gaps{}, touch{};
		bool operator==(const Cycle &o) const { return gaps == o.gaps && touch == o.touch; }
	};
	void frame(double elapsedSeconds) override;
	Cycle read() const;
	void write(const Cycle &wanted);
	double length() const; // s
	double momentOf(int stroke) const;
	juce::Rectangle<float> plot() const;
	float x(double seconds) const;
	float line(int stroke) const; // y of its string, the highest at the top
	float radius(int stroke) const;
	int under(juce::Point<float> position) const; // a stroke, END, or NONE
	juce::RangedAudioParameter *parameter(const char *id, int stroke) const;

	void hear(int stroke); // a drop, with its force

	UiContext &ui;
	NotePreview preview;
	int module = -1, held = NONE;
	double shownLength = 3.0; // s across, which waits for the hand to let go
	Cycle now, before;
	std::array<float, STRINGS> level{}; // of each string
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(StringsRoll)
};
