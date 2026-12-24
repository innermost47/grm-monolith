// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RandomNotes.h"
#include <cmath>
#include <memory>
#include <random>
#include <utility>
#include "../PluginProcessor.h"
#include "../core/HeardSteps.h"
#include "../core/ParameterRegistry.h"
#include "../core/MelodyConstants.hpp"
#include "../core/MelodyDraw.h"
#include "../core/MusicalScales.h"
#include "../core/PhraseEdit.h"
#include "../core/StringSetConstants.hpp"
#include "../core/StringSetSolver.h"
#include "Deletion.h"
#include "DrumKit.h"

using namespace instrument;

namespace
{
	std::vector<StrokeSpot> spotsOf(const DrumKit &kit)
	{
		std::vector<StrokeSpot> spots;
		for (int pad = 0; pad < DRUM_PADS; ++pad)
			if (kit.nameOf(pad).isNotEmpty() && kit.stroke(pad).plays())
				spots.push_back({DrumKit::keyOf(pad), kit.landing(pad)});
		return spots;
	}

	// The low keys of a sitar or a sarod pluck its open strings: a melody stays above them.
	int lowestOf(UiContext &ui, int track)
	{
		const auto &module = ui.modules.of(track);
		const auto set = static_cast<StringSet>(module.stringSet());
		return module.hasStringOptions() && courses::hasChikari(set) ? StringSetSolver::openKey(set, courses::INSTRUMENTS[set].melody[1]) : SEQ_NOTE_MIN;
	}

	// The register of the track, by whole octaves near what is written there.
	int centreOf(int track, const Phrase::Notes &written)
	{
		const int usual = melody::CENTRES[static_cast<std::size_t>(track) % std::size(melody::CENTRES)];
		double sum = 0.0;
		for (const auto &one : written)
			sum += one.note;
		const double away = written.empty() ? 0.0 : sum / static_cast<double>(written.size()) - usual;
		return usual + OCTAVE_SEMITONES * juce::roundToInt(away / OCTAVE_SEMITONES);
	}

	PhraseBank::Shared phraseOf(const SequencerData &data, PatternId id) { return data.phrases.enabled(id) ? data.phrases.get(id) : nullptr; }

	// The names of the tracks of a plan, of those that `which` takes.
	juce::String named(const DrawPlan &plan, const std::function<bool(PatternId)> &which)
	{
		juce::StringArray names;
		for (const auto id : plan.order())
			if (which(id))
				names.add(MODULE_NAMES[id.track]);
		return names.joinIntoString(", ");
	}
}

bool RandomNotes::canDraw(UiContext &ui, PatternId id)
{
	if (ui.modules.of(id.track).playsItself())
		return false;
	const auto phrase = phraseOf(ui.processor.getSequencerData(), id);
	return phrase == nullptr || (!phrase->drone && !phrase->locked[NOTE_LANE]); // a line is no melody of notes
}

DrawPlan RandomNotes::plan(UiContext &ui, const DrawPlan::Order &asked)
{
	return {ui.processor.getSequencerData(), asked, [&ui](PatternId id) { return canDraw(ui, id); }};
}

juce::String RandomNotes::followers(UiContext &ui, int track)
{
	return named(plan(ui, {ui.processor.getSequencerData().shown(track)}), [track](PatternId id) { return id.track != track; });
}

void RandomNotes::roll(UiContext &ui, juce::Component &asked, int track)
{
	if (const auto id = ui.processor.getSequencerData().shown(track); canDraw(ui, id))
		run(ui, asked, plan(ui, {id}));
}

void RandomNotes::rollAll(UiContext &ui, juce::Component &asked)
{
	const auto &data = ui.processor.getSequencerData();
	DrawPlan::Order all;
	for (int t = 0; t < place::SEATED; ++t)
		if (const auto id = data.shown(t); (!data.phrases.enabled(id) || !data.isEdited(id)) && canDraw(ui, id))
			all.push_back(id);
	run(ui, asked, plan(ui, all));
}

void RandomNotes::run(UiContext &ui, juce::Component &asked, const DrawPlan &plan)
{
	const auto throwThem = [&ui, &asked, plan]
	{
		ui.processor.edits().beginSequence();
		for (const auto id : plan.order())
			draw(ui, id, plan);
		ui.processor.edits().endSequence();
		asked.repaint();
	};
	const auto written = named(plan, [&](PatternId id)
	{
		const auto phrase = phraseOf(ui.processor.getSequencerData(), id);
		return phrase != nullptr && !phrase->notes.empty() && !phrase->diced;
	});
	if (written.isEmpty())
		return throwThem();
	Deletion::ask(ui, asked, "Random notes", "Replace the notes of " + written + " with random ones?" + Deletion::UNDO, throwThem, "Replace");
}

void RandomNotes::draw(UiContext &ui, PatternId id, const DrawPlan &plan)
{
	auto &data = ui.processor.getSequencerData();
	const int track = id.track;
	const bool written = data.phrases.enabled(id);
	const auto &rules = data.tracks[static_cast<std::size_t>(track)].draw;
	const auto what = static_cast<DrawWhat>(rules.what.load());
	auto grid = data.trackGrid(id);
	auto phrase = written ? data.phrases.edit(id) : Phrase{};
	const auto pattern = std::make_unique<TrackPattern>(); // a phrase, step by step
	if (written)
	{
		grid.bars = juce::jlimit(1, grid.mostBars(), static_cast<int>(std::ceil(phrase.length / grid.barQuarters() - 1e-6)));
		pattern->reset(track);
		PhraseEdit::toSteps(phrase, pattern->steps, grid);
	}
	const auto &steps = written ? pattern->steps : std::as_const(data).steps(id);
	const DrumKit kit(ui, track);
	MelodyDraw drawing(grid, std::random_device{}());
	drawing.keep(TrackPattern::read(steps, grid.count(), track), what);
	if (const int other = rules.track.load(); other != DrawRules::ALONE && !ui.modules.of(other).playsItself())
	{
		auto heard = HeardSteps::of(data, plan.heardOn(other), grid);
		if (DrumKit(ui, other).plays()) // its keys are strokes: it has a rhythm, and no notes
			for (auto &one : heard)
				one.notes = 0;
		drawing.listen(std::move(heard), static_cast<DrawBeside>(rules.beside.load()));
	}
	auto drawn = kit.plays() ? drawing.strokes(spotsOf(kit))
		: drawing.melody(MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load(), centreOf(track, written ? phrase.notes : PhraseEdit::notesOf(steps, grid, grid.sceneQuarters())), lowestOf(ui, track));
	if (!written)
		return data.writeSteps(id, drawn);
	if (what == DrawPitches && !phrase.notes.empty())
	{
		// The rhythm of a phrase is not on the steps: each note stays where the hand put it.
		for (auto &note : phrase.notes)
			note.note = drawn[static_cast<std::size_t>(juce::jlimit(0, grid.count() - 1, juce::roundToInt(note.start / grid.quarters())))].note;
	}
	else
	{
		if (phrase.chords) // notes that overlap ring together there: nothing slides
			for (auto &one : drawn)
				one.slide = false;
		TrackPattern::write(pattern->steps, drawn);
		phrase.notes = PhraseEdit::notesOf(pattern->steps, grid, phrase.length);
	}
	data.phrases.draw(id, std::move(phrase));
}
