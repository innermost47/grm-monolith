// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ParamValue.h"

ParamValue::ParamValue(UiContext &context, const juce::String &parameterId, juce::Colour colour, juce::Justification where)
	: ParamControl(context, parameterId, colour), side(where), link(context.state, parameterId, slider)
{
	slider.setName(parameterId);
	slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
	slider.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
	slider.setAlpha(0.0f); // the value is drawn here, larger than a slider would
	slider.setDoubleClickReturnValue(true, parameter.convertFrom0to1(parameter.getDefaultValue()));
	slider.onValueChange = [this] { repaint(); };
	slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
	addAndMakeVisible(slider);
	adopt(slider);
}

void ParamValue::frame(double elapsed)
{
	ParamControl::frame(elapsed);
	const float now = isShowing() ? ui.gestures.amount(getParameterId()).value_or(0.0f) : 0.0f;
	if (std::abs(now - movedBy) > 0.01f)
	{
		movedBy = now;
		repaint();
	}
}

void ParamValue::paint(juce::Graphics &g)
{
	const auto text = textOf ? textOf(slider.getValue()) : parameter.getCurrentValueAsText() + " " + parameter.getLabel();
	const auto &learn = isBeingLearned();
	g.setFont(juce::FontOptions(juce::jlimit(14.0f, 20.0f, getHeight() * 0.62f), getHeight() > 26 ? juce::Font::bold : juce::Font::plain));
	g.setColour((learn ? juce::Colour(ui::palette().amber) : juce::Colour(ui::palette().warmWhite).interpolatedWith(accent, juce::jmin(1.0f, std::abs(movedBy) * 3.0f)))
					.withMultipliedAlpha(isEnabled() ? 1.0f : 0.4f));
	g.drawFittedText(learn ? "Move it" : text.trim(), getLocalBounds(), side, 1, 0.7f);
}
