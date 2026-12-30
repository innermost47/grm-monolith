// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ValueKnob.h"

namespace instrument
{
	class TakeSession;
}

// Beside the take: how it comes and goes, and the way back to what was played.
class TakeFinish final : public juce::Component
{
public:
	explicit TakeFinish(instrument::TakeSession &session);
	void refresh();
	std::function<void()> onAct; // the keys go back to the take

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void wire(ValueKnob &knob, bool in);
	bool held = false; // a hand is on a knob
	instrument::TakeSession &take;
	ValueKnob fadeIn, fadeOut;
	juce::TextButton back{"Back to the original"};
	juce::Label said;
};
