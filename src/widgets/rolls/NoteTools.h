// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "widgets/knobs/NumberDrag.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/sequencer/tracks/TrackKnobs.h"

// What the chosen notes do, each number pulled or typed: their velocity, which is theirs, then the knobs a note shows. A knob
// moves for the time of these notes only: its curve is written there.
class NoteTools final : public juce::Component
{
public:
	NoteTools(TrackKnobs &knobs, PhraseSheet &sheet, PhraseRoll &roll);

	void refresh(); // once per frame
	void setTrack(int track);
	int width() const;
	std::function<void()> onAppear; // or goes away, or takes another width

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	struct Tool
	{
		int lane = instrument::NOTE_LANE; // that is, the velocity
		std::unique_ptr<NumberDrag> number;
		instrument::ControlView control;
		juce::Rectangle<float> icon;
	};
	void pull(const Tool &tool, int by, bool done);
	void type(const Tool &tool, const juce::String &text);
	float valueOf(int lane) const;			  // of the first of them: a velocity, or a travel
	float rest(int lane) const { return lane == instrument::NOTE_LANE ? 0.0f : knobs.travel(lane); }

	TrackKnobs &knobs;
	PhraseSheet &sheet;
	PhraseRoll &roll;
	std::vector<Tool> tools;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoteTools)
};
