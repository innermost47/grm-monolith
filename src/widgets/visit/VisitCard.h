// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>

// What is said at one stop of the visit, how far it is from the seat, and the way on.
class VisitCard final : public juce::Component
{
public:
	VisitCard();

	struct Words
	{
		juce::String title, text, leave, next;
		bool back = false, heard = false;
		int stop = 0, stops = 0;
	};
	void say(Words said);
	int heightNeeded() const;

	std::function<void()> onLeave, onBack, onNext, onHear;

	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = 460;

private:
	juce::Font textFont() const { return juce::Font(juce::FontOptions(16.0f)); }
	juce::TextLayout textLayout() const;

	Words words;
	juce::TextButton leave, back{"Back"}, next, hear{"Hear it"};
};
