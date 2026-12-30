// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/gestures/GestureMoveList.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/knobs/ParamButton.h"
#include "widgets/knobs/ParamIcon.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/SwitchRow.h"
#include "widgets/shell/Popover.h"
#include "widgets/gestures/WaveView.h"

// One gesture of a module: its movement, what it moves, its pace and its reach.
class GestureSlot final : public juce::Component, private FrameClock::Listener
{
public:
	enum class Layout
	{
		Card, // two rows, in a module's card
		Line, // one row of the Gestures view, with its number
		Page  // everything, in Focus
	};
	GestureSlot(UiContext &context, int module, int slot, Layout layout);
	~GestureSlot() override;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	void layValues(juce::Rectangle<int> row); // pace, in hertz or on the tempo, then reach

	UiContext &ui;
	const int module, slot;
	const Layout layout;
	const juce::String prefix;
	WaveView wave;
	MenuPill moves;
	std::unique_ptr<GestureMoveList> list;
	ParamKnob rate, division, depth;
	std::unique_ptr<ParamSwitch> tempo, triplet; // in words where there is room
	std::unique_ptr<ParamIcon> tempoIcon;
	std::unique_ptr<ParamButton> tripletKey;
	std::unique_ptr<Popover> picker;
	bool aims = false;
	int synced = -1;
};
