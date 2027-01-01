// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/tuning/TuningEvery.h"
#include <algorithm>
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"
#include "widgets/keys/tuning/TuningRows.h"

using namespace instrument;

TuningEvery::TuningEvery(UiContext &context) : ui(context), tuning(context.state), profile(context, TuningMenu::EVERY), tonic("Every tonic"), moved(context.state)
{
	setName("Scale of every module");
	tonic.setTooltip("Tonic of every module: the note its scale is counted from. Changing it carries the scales along.");
	tonic.onClick = [this]
	{
		auto list = tonics();
		list.showMenuAsync(ui::choiceOptions(tonic, list));
	};
	addAndMakeVisible(profile);
	addAndMakeVisible(tonic);
	for (int note = 0; note < OCTAVE_SEMITONES; ++note)
	{
		notes.push_back(std::make_unique<SharedNote>(ui, note, juce::Colour(ui::palette().gold)));
		addAndMakeVisible(*notes.back());
	}
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		const juce::String prefix(ParameterRegistry::modulePrefix(m));
		moved.add(prefix + temperament::TONIC_ID);
		for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			moved.add(prefix + juce::String(temperament::degreeId(d)));
		watchers.push_back(std::make_unique<ModuleControlWatcher>(ui.state, prefix, [this] { refresh(); }));
	}
	ui.frames.add(this);
}

TuningEvery::~TuningEvery() { ui.frames.remove(this); }

juce::PopupMenu TuningEvery::tonics()
{
	juce::PopupMenu list;
	const auto now = tuning.tonic();
	for (int note = 0; note < OCTAVE_SEMITONES; ++note)
	{
		juce::PopupMenu::Item line{juce::String(Tuning::pitchClassName(note))};
		line.setID(note + 1).setTicked(now == note);
		line.action = [self = juce::Component::SafePointer<TuningEvery>(this), note]
		{
			if (self)
				self->ui.processor.edits().changeSound([&] { self->tuning.setTonic(note); });
		};
		list.addItem(std::move(line));
	}
	return list;
}

void TuningEvery::frame(double)
{
	if (isShowing() && (moved.moved() | (rested != ui.view.module.load())))
		refresh();
}

void TuningEvery::refresh()
{
	rested = ui.view.module.load();
	const bool heard = std::any_of(watchers.begin(), watchers.end(), [](const auto &one) { return one->view(temperament::degreeId(0)).heard; });
	const auto from = tuning.tonic();
	tonic.setChoice(from ? juce::String(Tuning::pitchClassName(*from)) : juce::String("Mixed"));
	profile.setEnabled(heard);
	tonic.setEnabled(heard);
	for (int note = 0; note < OCTAVE_SEMITONES; ++note)
	{
		auto &one = *notes[static_cast<std::size_t>(note)];
		one.setEnabled(heard);
		one.refresh(tuning.commasOf(rested, note));
	}
	repaint();
}

void TuningEvery::paint(juce::Graphics &g)
{
	if (const auto from = tuning.tonic())
		TuningRows::markTonic(g, *notes[static_cast<std::size_t>(*from)], juce::Colour(ui::palette().gold), *from);
}

void TuningEvery::resized()
{
	std::vector<juce::Component *> rows;
	for (auto &note : notes)
		rows.push_back(note.get());
	TuningRows::place(getLocalBounds(), profile, tonic, rows);
}
