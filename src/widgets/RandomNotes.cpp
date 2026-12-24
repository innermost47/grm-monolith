// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RandomNotes.h"
#include <cmath>
#include <memory>
#include <random>
#include <utility>
#include "../PluginProcessor.h"
#include "../core/HeardSteps.h"
#include "../core/MelodyConstants.hpp"
#include "../core/MelodyDraw.h"
#include "../core/MusicalScales.h"
#include "../core/PhraseEdit.h"
#include "../core/StringSetConstants.hpp"
#include "../core/StringSetSolver.h"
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
}

bool RandomNotes::canDraw(UiContext &ui, int track)
{
	const auto &data = ui.processor.getSequencerData();
	if (ui.modules.of(track).playsItself())
		return false;
	const auto phrase = data.phrases.enabled(data.shown(track)) ? data.phrases.get(data.shown(track)) : nullptr;
	return phrase == nullptr || (!phrase->drone && !phrase->locked[NOTE_LANE]); // a line is no melody of notes
}

void RandomNotes::draw(UiContext &ui, int track)
{
	if (!canDraw(ui, track))
		return;
	auto &data = ui.processor.getSequencerData();
	const auto id = data.shown(track);
	const bool written = data.phrases.enabled(id);
	const auto &rules = data.tracks[static_cast<std::size_t>(track)].draw;
	const auto what = static_cast<DrawWhat>(rules.what.load());
	auto grid = data.trackGrid(track);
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
		auto heard = HeardSteps::of(data, other, grid);
		if (DrumKit(ui, other).plays()) // its keys are strokes: it has a rhythm, and no notes
			for (auto &one : heard)
				one.notes = 0;
		drawing.listen(std::move(heard), static_cast<DrawBeside>(rules.beside.load()));
	}
	auto drawn = kit.plays() ? drawing.strokes(spotsOf(kit))
		: drawing.melody(MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load(), centreOf(track, written ? phrase.notes : PhraseEdit::notesOf(steps, grid, grid.sceneQuarters())), lowestOf(ui, track));
	if (!written)
		return data.writeSteps(track, drawn);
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
	phrase.arrange();
	data.phrases.set(id, std::move(phrase));
}

void RandomNotes::drawSteps(UiContext &ui)
{
	const auto &data = ui.processor.getSequencerData();
	for (int t = 0; t < place::SEATED; ++t)
		if (const auto id = data.shown(t); !data.phrases.enabled(id) || !data.isEdited(id))
			draw(ui, t);
}
