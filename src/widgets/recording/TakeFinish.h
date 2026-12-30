// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ValueKnob.h"
#include "widgets/projects/FileQuestion.h"
#include "widgets/recording/ExportButton.h"
#include "widgets/recording/ExportChoice.h"

namespace instrument
{
	class TakeSession;
}

// Beside the take: how it comes and goes, its last touch, the file that is made of it, and the way back to what was played.
class TakeFinish final : public juce::Component
{
public:
	explicit TakeFinish(instrument::TakeSession &session);
	void refresh();
	void follow(); // with each picture: the export goes on
	std::function<void()> onAct; // the keys go back to the take

	juce::PopupMenu loudnessMenu();

	static constexpr int NARROW = 236, WIDE = 430, TALL = 408; // px: in a low window it stands on two columns
	static int widthFor(int height) { return height < TALL ? WIDE : NARROW; }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void wire(ValueKnob &knob, std::function<void(double)> turn);
	void turnExport(); // starts or stops
	void showReading();
	void place(juce::Rectangle<int> sound, juce::Rectangle<int> file);

	instrument::TakeSession &take;
	bool held = false; // a hand is on a knob
	ValueKnob fadeIn, fadeOut, compress;
	MenuPill loudness{"Loudness"};
	juce::Label reading, peak, said;
	ExportChoice choice;
	ExportButton make;
	juce::TextButton back{"Back to the original"}, show{"Show the export"};
	FileQuestion files;
	juce::Rectangle<int> loudnessName, exportName;
	bool busy = false, ended = false;
};
