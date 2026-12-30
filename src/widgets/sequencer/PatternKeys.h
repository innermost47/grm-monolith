// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/SequencerData.h"
#include "models/sequencer/SequenceClipboard.hpp"
#include "widgets/sequencer/SlotMenu.h"

// The patterns of a track in the scene that is shown. A click shows one, and the track switches at once or in Live at the bar while the others go
// on; the one that is still heard until then stays lit. A right click copies, pastes, clones or clears. Each may have an instrument
// of its own, which goes with it.
class PatternKeys final : public juce::Component
{
public:
	PatternKeys(UiContext &context, int module, instrument::SequenceClipboard &copied);

	void setModule(int shown);
	SlotRow &getRow() { return row; }
	SlotOffer offerOf(instrument::PatternId id) const;
	void act(SlotMenu::Act wanted, instrument::PatternId id); // what its menu does
	void resized() override;

private:
	instrument::PatternId idOf(int slot) const { return {data.editedScene.load(), module, slot}; }
	SlotLook lookOf(int slot) const;
	void pick(instrument::PatternId id);
	void showMenu(int slot);
	void clear(instrument::PatternId id);
	void write(instrument::PatternId id, const instrument::PatternSnapshot::Shared &pattern, const std::optional<instrument::PatternInstrument> &instrument);
	juce::String instrumentOf(instrument::PatternId id) const;
	template <class Change> void edit(instrument::PatternId id, Change change);

	UiContext &ui;
	int module;
	instrument::SequencerData &data;
	instrument::SequenceClipboard &clipboard;
	SlotRow row;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternKeys)
};
