// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/TuningScale.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "style/BrushStroke.h"

namespace
{
	constexpr int PILL = 32, GAP = 5;

	juce::String cents(double commas)
	{
		const int value = juce::roundToInt(commas * instrument::temperament::COMMA_CENTS);
		return (value > 0 ? "+" : "") + juce::String(value);
	}
}

TuningScale::TuningScale(UiContext &context, int module)
	: ui(context), prefix(instrument::ParameterRegistry::modulePrefix(module)), colour(ui::moduleColour(module)), profile(context, module),
	  tonic(context, prefix + instrument::temperament::TONIC_ID, colour), watcher(context.state, prefix, [this] { refresh(); })
{
	setName("Scale of " + juce::String(instrument::MODULE_NAMES[module]));
	tonic.getPill().setTooltip("Tonic: the note the scale is counted from. Changing it carries the whole scale along.");
	addAndMakeVisible(profile);
	addAndMakeVisible(tonic);
	layNotes(tonic.getChoice());
	ui.frames.add(this);
}

TuningScale::~TuningScale() { ui.frames.remove(this); }

void TuningScale::frame(double)
{
	if (tonic.getChoice() != laidOn)
		layNotes(tonic.getChoice());
}

void TuningScale::layNotes(int on)
{
	using namespace instrument;
	laidOn = on;
	notes.clear();
	for (int note = 0; note < OCTAVE_SEMITONES; ++note)
	{
		const int degree = Tuning::pitchClass(note - on);
		auto knob = std::make_unique<ParamKnob>(ui, prefix + juce::String(temperament::degreeId(degree)), colour, ParamKnob::Value::WithName);
		const juce::String name(Tuning::pitchClassName(note));
		knob->setCaption(name);
		knob->setText(cents);
		knob->getSlider().setTooltip(name + ", in cents away from equal temperament. A double-click brings it back.");
		addAndMakeVisible(*knob);
		notes.push_back(std::move(knob));
	}
	refresh();
	resized();
	repaint();
}

void TuningScale::refresh()
{
	const bool heard = watcher.view(instrument::temperament::degreeId(0)).heard;
	profile.setEnabled(heard);
	tonic.setEnabled(heard);
	for (auto &note : notes)
		note->setEnabled(heard);
}

void TuningScale::paint(juce::Graphics &g)
{
	if (laidOn < 0)
		return;
	const auto row = notes[static_cast<std::size_t>(laidOn)]->getBounds().toFloat();
	g.setColour(colour);
	g.fillPath(BrushStroke::drop({row.getX() + 5.0f, row.getCentreY() - 6.0f}, 2.8f, laidOn));
}

void TuningScale::resized()
{
	auto area = getLocalBounds();
	profile.setBounds(area.removeFromTop(PILL));
	area.removeFromTop(GAP);
	tonic.setBounds(area.removeFromTop(PILL));
	area.removeFromTop(GAP);
	const int count = static_cast<int>(notes.size());
	for (int i = 0; i < count; ++i)
	{
		const int row = count - 1 - i; // the low notes at the bottom
		notes[static_cast<std::size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(area.getX(), area.getY() + area.getHeight() * row / count, area.getRight(), area.getY() + area.getHeight() * (row + 1) / count));
	}
}
