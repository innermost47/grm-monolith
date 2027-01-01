// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/tuning/SharedNote.h"
#include "PluginProcessor.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"
#include "widgets/keys/tuning/TuningRows.h"
#include "widgets/knobs/ParamControl.h"

using instrument::temperament::MAX_COMMAS;

SharedNote::SharedNote(UiContext &context, int which, juce::Colour colour)
	: ui(context), tuning(context.state), note(which), name(instrument::Tuning::pitchClassName(which)), dial(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox)
{
	setName("Every " + name);
	dial.setName("all_tune_" + name);
	dial.setTitle(name);
	dial.setColour(juce::Slider::rotarySliderFillColourId, colour);
	dial.setRange(-MAX_COMMAS, MAX_COMMAS);
	dial.setDoubleClickReturnValue(true, 0.0);
	dial.setTooltip("Every module: " + TuningRows::tipOf(name));
	dial.textFromValueFunction = TuningRows::cents;
	dial.onDragStart = [this] { hold(true); };
	dial.onDragEnd = [this] { hold(false); };
	dial.onValueChange = [this]
	{
		if (!held.empty())
			tuning.setNote(note, dial.getValue());
		agrees = true;
		repaint();
	};
	addAndMakeVisible(dial);
}

SharedNote::~SharedNote() { hold(false); }

void SharedNote::hold(bool on)
{
	if (on != held.empty())
		return;
	auto &edits = ui.processor.edits();
	if (on)
	{
		edits.beginSound();
		held = tuning.knobsOf(note);
		for (auto *knob : held)
			knob->beginChangeGesture(); // the host may record them
		return;
	}
	for (auto *knob : std::exchange(held, {}))
		knob->endChangeGesture();
	edits.endSound();
}

void SharedNote::refresh(double resting)
{
	dial.setPopupDisplayEnabled(true, false, ui::popupParent(*this)); // inside the window, as every knob
	if (!held.empty())
		return;
	const auto now = tuning.commas(note);
	dial.setValue(now.value_or(resting), juce::dontSendNotification);
	agrees = now.has_value();
	repaint();
}

void SharedNote::resized()
{
	const int side = juce::jmax(0, getHeight() - ParamControl::CAPTION_HEIGHT);
	dial.setBounds(getLocalBounds().removeFromTop(side).withSizeKeepingCentre(juce::jmin(getWidth(), side + 12), side));
}

void SharedNote::paint(juce::Graphics &g)
{
	const auto line = getLocalBounds().removeFromBottom(ParamControl::CAPTION_HEIGHT);
	const int middle = getWidth() * 9 / 20;
	const float alpha = isEnabled() ? 1.0f : 0.35f;
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(ui::palette().warmWhite).withMultipliedAlpha(alpha));
	g.drawFittedText(name, line.withWidth(middle), juce::Justification::centredRight, 1, 0.7f);
	g.setColour(juce::Colour(ui::palette().mediumGrey).withMultipliedAlpha(alpha));
	g.drawFittedText(agrees ? TuningRows::cents(dial.getValue()) : juce::String("..."), line.withTrimmedLeft(middle + 4), juce::Justification::centredLeft, 1, 0.7f);
}
