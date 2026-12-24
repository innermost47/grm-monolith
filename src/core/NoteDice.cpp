// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/NoteDice.h"
#include <cmath>
#include <memory>
#include <random>
#include <utility>
#include "PluginProcessor.h"
#include "core/DrumKit.h"
#include "core/HeardSteps.h"
#include "core/MelodyConstants.hpp"
#include "core/MelodyDraw.h"
#include "core/ModulePower.hpp"
#include "core/ModuleStrings.h"
#include "core/MusicalScales.h"
#include "core/ParameterRegistry.h"
#include "core/PhraseEdit.h"
#include "core/StringSetConstants.hpp"
#include "core/StringSetSolver.h"

namespace instrument
{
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
	}

	NoteDice::NoteDice(GrmMonolithAudioProcessor &owner) : processor(owner), data(owner.getSequencerData()) {}

	int NoteDice::read(int track, const char *suffix) const
	{
		return juce::roundToInt(processor.getAPVTS().getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(track)) + suffix)->load());
	}

	bool NoteDice::hasStrings(int track) const
	{
		return ModuleStrings::present(power::soundingBody(static_cast<float>(read(track, power::ID)), read(track, "geom")), read(track, "keytrack") != 0);
	}

	bool NoteDice::playsItself(int track) const
	{
		return ModuleStrings::isTanpura(hasStrings(track), read(track, "string_set")) && read(track, AUTO_TANPURA_ID) != 0;
	}

	// The low keys of a sitar or a sarod pluck its open strings: a melody stays above them.
	int NoteDice::lowestOf(int track) const
	{
		const auto set = static_cast<StringSet>(read(track, "string_set"));
		return hasStrings(track) && courses::hasChikari(set) ? StringSetSolver::openKey(set, courses::INSTRUMENTS[set].melody[1]) : SEQ_NOTE_MIN;
	}

	bool NoteDice::canDraw(PatternId id) const
	{
		if (playsItself(id.track))
			return false;
		const auto phrase = phraseOf(data, id);
		return phrase == nullptr || (!phrase->drone && !phrase->locked[NOTE_LANE]); // a line is no melody of notes
	}

	DrawPlan NoteDice::plan(const DrawPlan::Order &asked) const
	{
		return {data, asked, [this](PatternId id) { return canDraw(id); }};
	}

	DrawPlan NoteDice::one(int track) const
	{
		const auto id = data.shown(track);
		return plan(canDraw(id) ? DrawPlan::Order{id} : DrawPlan::Order{});
	}

	// Its steps play, or its roll is blank, or holds what the dice drew.
	bool NoteDice::isFree(PatternId id) const
	{
		const auto phrase = phraseOf(data, id);
		return phrase == nullptr || phrase->diced || !data.isEdited(id);
	}

	DrawPlan NoteDice::every() const
	{
		DrawPlan::Order all;
		for (int t = 0; t < place::SEATED; ++t)
			if (const auto id = data.shown(t); isFree(id) && canDraw(id))
				all.push_back(id);
		return plan(all);
	}

	juce::String NoteDice::named(const DrawPlan &plan, const std::function<bool(PatternId)> &which)
	{
		juce::StringArray names;
		for (const auto id : plan.order())
			if (which(id))
				names.add(MODULE_NAMES[id.track]);
		return names.joinIntoString(", ");
	}

	void NoteDice::roll(const DrawPlan &plan, int series) const
	{
		processor.edits().beginSequence();
		for (const auto id : plan.order())
			draw(id, plan);
		processor.edits().endSequence(series);
	}

	void NoteDice::draw(PatternId id, const DrawPlan &plan) const
	{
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
		const DrumKit kit(processor, track);
		MelodyDraw drawing(grid, std::random_device{}());
		drawing.keep(TrackPattern::read(steps, grid.count(), track), what);
		if (const int other = rules.track.load(); other != DrawRules::ALONE && !playsItself(other))
		{
			auto heard = HeardSteps::of(data, plan.heardOn(other), grid);
			if (DrumKit(processor, other).plays()) // its keys are strokes: it has a rhythm, and no notes
				for (auto &one : heard)
					one.notes = 0;
			drawing.listen(std::move(heard), static_cast<DrawBeside>(rules.beside.load()));
		}
		auto drawn = kit.plays() ? drawing.strokes(spotsOf(kit))
			: drawing.melody(MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load(), centreOf(track, written ? phrase.notes : PhraseEdit::notesOf(steps, grid, grid.sceneQuarters())), lowestOf(track));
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
}
