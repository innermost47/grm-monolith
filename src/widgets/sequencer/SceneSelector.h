// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <optional>
#include "models/scenes/SceneSnapshot.hpp"
#include "core/sequencer/EditHistory.h"
#include "models/sequencer/SequencerData.h"
#include "models/window/ui.hpp"
#include "widgets/sequencer/steps/CellRow.h"
#include "widgets/sequencer/SlotMenu.h"
#include "widgets/shell/UiContext.h"

// The scenes in the sequencer's header: LIVE, the banks A to D and the shown bank's 16 scenes. The edited scene is lit in gold, the
// scenes in use are marked, and the one that plays is lit in light gold. In Live mode a click queues a launch at the next bar; the
// scene that waits blinks. A right click copies, pastes, clones or clears a scene, and
// links it, or a bank, to a pad.
class SceneSelector : public juce::Component, public juce::TooltipClient, private FrameClock::Listener
{
public:
	explicit SceneSelector(UiContext &context);
	~SceneSelector() override;
	void showSelectedBank();

	// Called when the steps the grid shows may have changed (another scene edited, pasted or cleared).
	std::function<void()> onScenesChanged;
	void act(SlotMenu::Act wanted, int scene); // what its menu does

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	juce::String getTooltip() override; // of the banks

private:
	void frame(double elapsedSeconds) override;
	int sceneAt(int slot) const;
	void showBank(int bank);
	SlotLook lookOf(int slot) const;
	void pick(int scene);
	void showMenu(int slot);
	void clear(int scene);
	void scenesChanged();

	UiContext &ui;
	instrument::SequencerData &seqData;
	instrument::EditHistory &edits;
	juce::TextButton liveButton{"LIVE"};
	SlotRow slots;
	CellRow banks;
	int drawnBank = -1, drawnEdited = -1, drawnPlaying = -1; // under the banks
	std::optional<instrument::SceneSnapshot> clipboard;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SceneSelector)
};
