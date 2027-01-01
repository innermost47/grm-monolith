// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"
#include "models/modules/ControlView.hpp"

// One parameter in the window, its name with it: greyed where it is not heard, showing the MIDI controller it follows or
// waits for, opening the MIDI Learn menu with a right click.
class ParamControl : public juce::Component, protected FrameClock::Listener
{
public:
	ParamControl(UiContext &context, const juce::String &parameterId, juce::Colour accent);
	~ParamControl() override;

	const juce::String &getParameterId() const { return id; }
	void setCaption(const juce::String &text);
	const juce::String &getCaption() const { return caption; }
	// What the knob means for its body and exciter (ModuleControls).
	void setView(const instrument::ControlView &view);
	bool isInSight() const { return isEnabled() || reasoned; } // a knob that nothing hears stays there if it can say why

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void parentHierarchyChanged() override;

	static constexpr int CAPTION_HEIGHT = 18;

protected:
	void frame(double elapsedSeconds) override;
	virtual juce::Rectangle<int> captionBounds() const = 0;
	virtual juce::Justification captionSide() const { return juce::Justification::centred; }
	// The part that is touched: it opens the menu and holds the tooltip.
	void adopt(juce::Component &touched);
	// The value of `slider` in a bubble while it moves. It is drawn inside the window: on the desktop it would have a scale of
	// its own, and take the clicks that fall under it.
	void tellWhileDragged(juce::Slider &slider);
	// A double-click on `slider` brings it back where the loaded sound has it.
	void returnToRest(juce::Slider &slider) { resting = &slider; }
	bool isBeingLearned() const { return midi == Midi::Waiting || midi == Midi::WaitingDark; }

	UiContext &ui;
	const juce::Colour accent;
	juce::RangedAudioParameter &parameter;

private:
	enum class Midi { None, Mapped, Waiting, WaitingDark };
	Midi midiState() const;
	juce::String id, caption, ownTip;
	bool reasoned = false; // the tooltip says what the knob acts on here
	const int index; // in the registry
	Midi midi = Midi::None;
	int controller = -1, controllers = 0;
	bool veiled = false;
	juce::Component *touchedPart = nullptr;
	juce::Slider *told = nullptr, *resting = nullptr;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ParamControl)
};
