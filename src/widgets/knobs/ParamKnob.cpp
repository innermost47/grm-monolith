// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ParamKnob.h"
#include <utility>
#include "PluginProcessor.h"
#include "core/feel/AttackField.h"
#include "core/modules/ParameterRegistry.h"
#include "core/gestures/PhraseLane.h"
#include "style/Theme.hpp"
#include "widgets/knobs/BoundSlider.h"
#include "widgets/keys/tuning/TuneSlider.h"

namespace
{
	constexpr int MAX_DIAL = 62;
}

ParamKnob::ParamKnob(UiContext &context, const juce::String &parameterId, juce::Colour colour, Value where) : ParamControl(context, parameterId, colour), place(where)
{
	forceDial = parameterId.endsWith("_force");
	if (forceDial || parameterId.endsWith("_hardness"))
		for (int i = 0; i < instrument::NUM_MODULES; ++i)
			if (parameterId == juce::String(instrument::ParameterRegistry::modulePrefix(i)) + (forceDial ? "force" : "hardness"))
				feelModule = i;
	if (parameterId.endsWith("_pitch"))
		slider = std::make_unique<TuneSlider>();
	else
		slider = std::make_unique<BoundSlider>();
	slider->setName(parameterId);
	slider->setColour(juce::Slider::rotarySliderFillColourId, colour);
	link = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(ui.state, parameterId, *slider);
	// The attachment gives the parameter's own text, all its decimals included.
	slider->textFromValueFunction = [unit = parameter.getLabel()](double v) { return ui::formatCompactSliderValue(v, unit); };
	slider->updateText();
	returnToRest(*slider);
	tellWhileDragged(*slider);
	slider->onValueChange = [this]
	{
		if (showsValue())
			repaint();
	};
	slider->onDragStart = [this]
	{
		hold(true);
		if (ui.touched)
			ui.touched(getParameterId());
	};
	slider->onDragEnd = [this] { hold(false); };
	addAndMakeVisible(*slider);
	adopt(*slider);
}

ParamKnob::~ParamKnob() { hold(false); }

// In the hand, a knob is heard in place of its curve.
void ParamKnob::hold(bool on)
{
	if (std::exchange(held, on) == on)
		return;
	const auto &id = getParameterId();
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		for (int t = instrument::LfoNone + 1; t < instrument::PHRASE_LANES; ++t)
			if (id == juce::String(instrument::ParameterRegistry::modulePrefix(m) + instrument::PhraseLane::id(t)))
				ui.processor.getPhraseRecorder().hold(m, t, on);
}

void ParamKnob::setBound(std::function<double(double)> bound)
{
	if (auto *one = dynamic_cast<BoundSlider *>(slider.get()))
		one->bound = std::move(bound);
}

void ParamKnob::setText(std::function<juce::String(double)> textOf)
{
	slider->textFromValueFunction = std::move(textOf);
	slider->updateText();
	repaint();
}

juce::Rectangle<int> ParamKnob::captionBounds() const
{
	if (place == Value::Beside || place == Value::Hidden)
		return {};
	const int dial = juce::jmin(getHeight() - textHeight(), MAX_DIAL);
	const juce::Rectangle<int> line(0, (getHeight() - dial - textHeight()) / 2 + dial, getWidth(), CAPTION_HEIGHT);
	return place == Value::WithName ? line.withTrimmedRight(getWidth() * 11 / 20) : line;
}

juce::Rectangle<int> ParamKnob::valueBounds() const
{
	if (place == Value::Beside)
		return slider->getBounds().withX(slider->getRight() + 2).withRight(getWidth());
	if (place == Value::WithName)
		return captionBounds().withX(captionBounds().getRight() + 4).withRight(getWidth());
	return captionBounds().translated(0, CAPTION_HEIGHT - 1);
}

void ParamKnob::resized()
{
	if (place == Value::Beside)
	{
		const int side = juce::jmin(getHeight(), getWidth() / 2);
		slider->setBounds(0, (getHeight() - side) / 2, side, side);
		return;
	}
	if (place == Value::Hidden)
	{
		const int side = juce::jmin(getWidth(), getHeight(), MAX_DIAL);
		slider->setBounds(getLocalBounds().withSizeKeepingCentre(side, side));
		return;
	}
	const auto name = captionBounds();
	const int dial = juce::jmin(getHeight() - textHeight(), MAX_DIAL);
	slider->setBounds(juce::Rectangle<int>(0, name.getY() - dial, getWidth(), dial).withSizeKeepingCentre(juce::jmin(getWidth(), dial + 12), dial));
}

void ParamKnob::paint(juce::Graphics &g)
{
	ParamControl::paint(g);
	if (!showsValue())
		return;
	g.setColour(juce::Colour(ui::palette().mediumGrey).withMultipliedAlpha(isEnabled() ? 1.0f : 0.35f));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(slider->getTextFromValue(slider->getValue()), valueBounds(), place == Value::Under ? juce::Justification::centred : juce::Justification::centredLeft, 1, 0.7f);
}

void ParamKnob::paintOverChildren(juce::Graphics &g)
{
	if (!asks)
		return;
	const auto dial = slider->getBounds().toFloat();
	g.setColour(juce::Colour(ui::palette().amber));
	g.fillEllipse(dial.withSizeKeepingCentre(dial.getWidth() * 0.3f, dial.getWidth() * 0.3f));
}

void ParamKnob::frame(double elapsed)
{
	ParamControl::frame(elapsed);
	if (!isShowing())
		return;
	if (const bool now = (place == Value::Hidden || place == Value::Beside) && isBeingLearned() && ui.blink; std::exchange(asks, now) != now)
		repaint();
	using Style = grm::CustomLookAndFeel;
	Style::setModulation(*slider, Style::Mover::Gesture, isEnabled() ? ui.gestures.amount(getParameterId()) : std::nullopt);
	Style::setCurved(*slider, isEnabled() && ui.sequence.isCurved(getParameterId()));
	Style::setModulation(*slider, Style::Mover::Sequence, !isEnabled() ? std::nullopt : mover ? mover() : ui.sequence.position(getParameterId()));
	if (feelModule >= 0)
	{
		const auto &feel = ui.processor.getSequencerData().feel;
		const auto &dial = feel.dials[feelModule];
		const float played = (forceDial ? dial.playedForce : dial.playedHardness).load(std::memory_order_relaxed);
		std::optional<float> position;
		if (played >= 0.0f && feel.hears(feelModule) && isEnabled())
			position = parameter.convertTo0to1(played);
		Style::setModulation(*slider, Style::Mover::Feel, position);
	}
}
