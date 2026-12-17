// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <optional>
#include "../models/PatternSnapshot.hpp"
#include "../core/EditHistory.h"
#include "../models/SequencerData.h"
#include "../models/ui.hpp"
#include "IconChoiceSelector.h"

// The pattern bank in the sequencer's header: the MIDI mode (keys play notes or patterns), the banks A to D and
// the shown bank's 16 patterns. The edited pattern is lit in gold, the patterns in use are marked, and the audio
// pattern is lit in light gold. In Live mode a click queues a bar-boundary launch; the pending slot blinks gold.
// A right click copies, pastes, clones or clears a pattern. Refreshed by VBlankAttachment.
class PatternSelector : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
	PatternSelector(instrument::SequencerData &data, instrument::EditHistory &history, juce::AudioProcessorValueTreeState &apvts);
	void showSelectedBank();

	// Called when the steps the grid shows may have changed (another pattern edited, pasted or cleared).
	std::function<void()> onPatternsChanged;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;
	void timerCallback() override;

private:
	// What the selector last drew: a frame repaints only when one of them changes.
	struct Shown
	{
		int edited = -1, playing = -1, bank = -1, pending = -1;
		bool liveMode = false;
		std::uint16_t used = 0; // one bit per pattern of the shown bank

		bool operator==(const Shown &other) const
		{
			return edited == other.edited && playing == other.playing && bank == other.bank && pending == other.pending &&
				   liveMode == other.liveMode && used == other.used;
		}
	};

	juce::Rectangle<float> bankBounds(int bank) const;
	juce::Rectangle<float> slotBounds(int slot) const;
	int bankAt(juce::Point<float> position) const;
	int slotAt(juce::Point<float> position) const;
	Shown current() const;
	void edit(int pattern);
	void queueLaunch(int pattern);
	void showMenu(int pattern);
	void patternsChanged();

	instrument::SequencerData &seqData;
	instrument::EditHistory &edits;
	IconChoiceSelector midiMode;
	juce::TextButton liveButton{"LIVE"};
	ui::Palette palette;
	int shownBank = 0;
	int hoveredSlot = -1;
	bool blinkOn = true;
	Shown drawn;
	std::optional<instrument::PatternSnapshot> clipboard;
	juce::Rectangle<float> banksArea, slotsArea;
	juce::VBlankAttachment vblankAttachment;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternSelector)
};
