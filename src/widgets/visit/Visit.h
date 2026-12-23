// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "../SongStart.h"
#include "../UiContext.h"
#include "Curtain.h"
#include "VisitCard.h"

// The first visit, over the real window: a curtain, one light that goes from place to place, a few words at each, then the seat.
// What it lights can be touched where that leads nowhere else. It writes nothing in the project, and gives the view back as it was.
class Visit final : public juce::Component, private FrameClock::Listener
{
public:
	Visit(UiContext &context, juce::Component &window, SongStart starts);
	~Visit() override;

	std::function<void()> onClose; // asked by a hand, once
	void giveBack(); // the view and what was docked under it; the desk is to be laid out again
	juce::Rectangle<int> lighted() const { return to.getSmallestIntegerContainer(); } // where the light goes, empty for nowhere

	void paint(juce::Graphics &g) override;
	void resized() override;
	bool hitTest(int x, int y) override;
	bool keyPressed(const juce::KeyPress &key) override;

private:
	// Of the session, before.
	struct Place
	{
		int view, module, topic, side;
		bool sequencer, keyboard, mixer, phraseWhole;
	};

	void frame(double elapsedSeconds) override;
	void go(int to);
	void next();
	void hear();
	void hush();
	void findLit();
	void followHand();
	void placeCard();
	juce::Rectangle<float> litNow() const;

	UiContext &ui;
	juce::Component &window; // holds the desk under this one, which may be built again at any time
	SongStart songs;
	const Place before;
	const int sounding; // the first module that can be heard, -1 for none
	const int module;	// it, or the one that was shown
	int stop = 0;
	juce::Component::SafePointer<juce::Component> lit;
	juce::Rectangle<float> from, to, shown;
	double travelled = 1.0; // 0 to 1, of the light on its way
	double ringing = 0.0;	// s, until the key is lifted
	Curtain curtain;
	VisitCard card;
};
