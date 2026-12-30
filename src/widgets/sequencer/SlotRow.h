// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/window/SlotLook.hpp"
#include "widgets/sequencer/steps/CellRow.h"
#include "widgets/shell/UiContext.h"

// Numbered keys side by side, one of which is shown: the scenes of a bank, the patterns of a track. Whoever holds it says how each
// looks. The one that waits for its bar blinks at the tempo.
class SlotRow final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	SlotRow(UiContext &context, int count);
	~SlotRow() override;

	std::function<SlotLook(int slot)> look;
	std::function<juce::String(int slot)> tip;
	std::function<void(int slot)> onPick, onMenu;

	void setModule(int inkOf); // -1: the gold of what belongs to all of them
	juce::Rectangle<float> slotBounds(int slot) const { return cells.cell(slot); }
	void refresh();

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &e) override;

private:
	void frame(double elapsedSeconds) override;
	void hover(int slot);
	void paintSlot(juce::Graphics &g, int slot) const;

	UiContext &ui;
	CellRow cells;
	std::vector<SlotLook> looks; // as they are drawn
	int module = -1, hovered = -1;
	bool lit = true;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SlotRow)
};
