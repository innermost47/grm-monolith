// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/tuning/TuningScale.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "widgets/keys/tuning/TuningRows.h"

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
		knob->setText(TuningRows::cents);
		knob->getSlider().setTooltip(TuningRows::tipOf(name));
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
	if (laidOn >= 0)
		TuningRows::markTonic(g, *notes[static_cast<std::size_t>(laidOn)], colour, laidOn);
}

void TuningScale::resized()
{
	std::vector<juce::Component *> rows;
	for (auto &note : notes)
		rows.push_back(note.get());
	TuningRows::place(getLocalBounds(), profile, tonic, rows);
}
