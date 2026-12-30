// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamControl.h"

// One sympathetic string: as high as it sounds. Pulled up or down it is tuned by itself; a double-click gives it back to the
// raga; a click lists its notes.
class TarabWire final : public ParamControl
{
public:
	TarabWire(UiContext &context, int module, int index);

	void setRaga(int raga, int tonic);
	int pitch() const; // MIDI note, -1 when silent
	bool isPinned() const;

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	juce::Rectangle<float> run() const; // where its end goes up and down
	float heightOf(int note) const;
	void describe();
	void open();

	const int index;
	int raga = 0, tonic = 0, choice = 0, from = 0;
	bool pulled = false;
	juce::ParameterAttachment link;
};
