// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"

// What the instrument of a module is called, wherever the module is shown. A double-click, or edit(), gives it another name;
// an empty one gives it back its own. The name goes with the sound.
class InstrumentName final : public juce::Label, private FrameClock::Listener
{
public:
	InstrumentName(UiContext &context, int module);
	~InstrumentName() override;

	void setModule(int newModule);
	void setInk(juce::Colour ink) { setColour(textColourId, ink); }
	void edit(); // nothing while the module is silent

private:
	void frame(double elapsedSeconds) override;
	void refresh();
	void textWasEdited() override;
	juce::TextEditor *createEditorComponent() override;

	UiContext &ui;
	int module;
	int shown = -1; // the version of the names
};
