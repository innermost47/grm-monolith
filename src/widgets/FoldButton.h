// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "UiContext.h"

// The left of a track, open or folded: an arrow and the name of its module. A click folds the track on a line, or opens it. The name
// of the module that is worked on stands on its colour.
class FoldButton final : public juce::Button, private FrameClock::Listener
{
public:
	enum class Track { Open, Folded };
	FoldButton(UiContext &context, int module, Track track);
	~FoldButton() override;

	void setAlone(bool isAlone); // in detail: nothing to fold
	void setHeard(bool isHeard); // else it is paler
	int nameEnd() const;		 // px, in what holds it

	void paintButton(juce::Graphics &g, bool over, bool down) override;

private:
	void frame(double elapsedSeconds) override;
	juce::Font font() const;
	int nameStart() const;

	UiContext &ui;
	const int module;
	const Track track;
	bool alone = false, heard = true, chosen = false;
	int told = -1; // the version of the names
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FoldButton)
};
