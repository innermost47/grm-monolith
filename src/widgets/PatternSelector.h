// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <optional>
#include "../models/PatternSnapshot.hpp"
#include "../models/SequencerData.h"
#include "../models/ui.hpp"
#include "IconChoiceSelector.h"

// The pattern bank in the sequencer's header: the MIDI mode (keys play notes or patterns), the banks A to D and
// the shown bank's 16 patterns. The edited pattern is lit in gold, the patterns in use are marked, the one the
// audio plays is lit in light gold with a gold border (its bank outlined in gold, when another is shown). A click
// edits a pattern; a right click copies, pastes, clones or clears it. Refreshed by VBlankAttachment.
class PatternSelector : public juce::Component, public juce::SettableTooltipClient
{
public:
	PatternSelector(instrument::SequencerData &data, juce::AudioProcessorValueTreeState &apvts);

	// Called when the steps the grid shows may have changed (another pattern edited, pasted or cleared).
	std::function<void()> onPatternsChanged;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;

private:
	// What the selector last drew: a frame repaints only when one of them changes.
	struct Shown
	{
		int edited = -1, playing = -1, bank = -1;
		std::uint16_t used = 0; // one bit per pattern of the shown bank

		bool operator==(const Shown &other) const
		{
			return edited == other.edited && playing == other.playing && bank == other.bank && used == other.used;
		}
	};

	juce::Rectangle<float> bankBounds(int bank) const;
	juce::Rectangle<float> slotBounds(int slot) const;
	int bankAt(juce::Point<float> position) const;
	int slotAt(juce::Point<float> position) const;
	Shown current() const;
	void edit(int pattern);
	void showMenu(int pattern);
	void patternsChanged();

	instrument::SequencerData &seqData;
	IconChoiceSelector midiMode;
	ui::Palette palette;
	int shownBank = 0;
	int hoveredSlot = -1;
	Shown drawn;
	std::optional<instrument::PatternSnapshot> clipboard;
	juce::Rectangle<float> banksArea, slotsArea;
	juce::VBlankAttachment vblankAttachment;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternSelector)
};
