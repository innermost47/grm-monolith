// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/NoteDice.h"
#include <cmath>
#include <algorithm>
#include <memory>
#include <numeric>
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

		double middleOf(const Phrase::Notes &written)
		{
			return std::accumulate(written.begin(), written.end(), 0.0, [](double sum, const PhraseNote &one) { return sum + one.note; }) / static_cast<double>(std::max<std::size_t>(1, written.size()));
		}

		// The register of the track, by whole octaves near what a hand wrote there. An intense throw goes up: its own notes would take the
		// next one further each time, so it says where it was.
		int centreOf(PatternId id, const Phrase::Notes &written, const DiceRegister &drawn)
		{
			if (drawn.centre > 0 && drawn.pattern == id && !written.empty() && juce::approximatelyEqual(middleOf(written), drawn.middle))
				return drawn.centre;
			const int usual = melody::CENTRES[static_cast<std::size_t>(id.track) % std::size(melody::CENTRES)];
			const double away = written.empty() ? 0.0 : middleOf(written) - usual;
			const int octaves = static_cast<int>((std::abs(away) + OCTAVE_SEMITONES - melody::OTHER_OCTAVE) / OCTAVE_SEMITONES);
			return usual + OCTAVE_SEMITONES * (away < 0.0 ? -octaves : octaves);
		}

		PhraseBank::Shared phraseOf(const SequencerData &data, PatternId id) { return data.phrases.enabled(id) ? data.phrases.get(id) : nullptr; }
	}

	NoteDice::NoteDice(GrmMonolithAudioProcessor &owner) : processor(owner), data(owner.getSequencerData()) {}

	bool NoteDice::playsItself(int track) const { return ModuleStrings(processor.getAPVTS(), track).playsItself(); }

	// The low keys of a sitar or a sarod pluck its open strings: a melody stays above them.
	int NoteDice::lowestOf(int track) const
	{
		const ModuleStrings strings(processor.getAPVTS(), track);
		const auto set = strings.set();
		return strings.any() && courses::hasChikari(set) ? StringSetSolver::openKey(set, courses::INSTRUMENTS[set].melody[1]) : SEQ_NOTE_MIN;
	}

	bool NoteDice::canDraw(PatternId id) const
	{
		if (playsItself(id.track))
			return false;
		const auto phrase = phraseOf(data, id);
		return phrase == nullptr || (!phrase->drone && !phrase->locked[NOTE_LANE]); // a line is no melody of notes
	}

	bool NoteDice::joins(int track) const { return data.tracks[static_cast<std::size_t>(track)].draw.joins.load(); }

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

	// Who plays the most takes its place first; between equals, chance decides.
	DrawPlan NoteDice::these(const std::vector<int> &tracks) const
	{
		DrawPlan::Order all;
		for (const int track : tracks)
			if (const auto id = data.shown(track); joins(track) && canDraw(id))
				all.push_back(id);
		std::shuffle(all.begin(), all.end(), std::mt19937(std::random_device{}()));
		const auto &wave = processor.diceWave();
		std::stable_sort(all.begin(), all.end(), [&wave](PatternId a, PatternId b) { return wave.intensity(a.track) > wave.intensity(b.track); });
		return {data, all, [this](PatternId id) { return joins(id.track) && canDraw(id); }}; // nor as the follower of another
	}

	DrawPlan NoteDice::every() const
	{
		std::vector<int> all;
		for (int t = 0; t < place::SEATED; ++t)
			if (isFree(data.shown(t)))
				all.push_back(t);
		return these(all);
	}

	bool NoteDice::isOn(int track) const
	{
		const auto prefix = juce::String(ParameterRegistry::modulePrefix(track));
		const auto of = [&](const char *id) { return processor.getAPVTS().getRawParameterValue(prefix + id)->load(); };
		return power::soundingBody(of(power::ID), juce::roundToInt(of("geom"))) != GEOM_OFF;
	}

	std::vector<int> NoteDice::playing() const
	{
		std::vector<int> all, on;
		const auto plan = every();
		for (const auto id : plan.order())
		{
			all.push_back(id.track);
			if (isOn(id.track))
				on.push_back(id.track);
		}
		return on.empty() ? all : on;
	}

	Phrase::Notes NoteDice::writtenIn(PatternId id) const
	{
		if (const auto phrase = phraseOf(data, id))
			return phrase->notes;
		const auto grid = data.trackGrid(id);
		return PhraseEdit::notesOf(std::as_const(data).steps(id), grid, grid.sceneQuarters());
	}

	// Those that would be heard with it. The track it listens to on purpose has its own rule.
	Company NoteDice::companyOf(PatternId id, const DrawPlan &plan, const SequencerGrid &grid, unsigned awaited) const
	{
		Company company;
		for (int t = 0; t < place::SEATED; ++t)
		{
			if (t == id.track || (awaited >> t & 1u) != 0 || t == data.tracks[static_cast<std::size_t>(id.track)].draw.track.load() || !data.isAudible(t) || !data.tracks[static_cast<std::size_t>(t)].requested.load() || !isOn(t) || playsItself(t))
				continue;
			const auto other = plan.heardOn(t);
			auto heard = HeardSteps::of(data, other, grid);
			const auto written = writtenIn(other);
			if (DrumKit(processor, t).plays()) // its keys are strokes, no notes
				for (auto &one : heard)
					one.notes = 0;
			else if (!written.empty())
				company.registers.push_back(middleOf(written));
			company.add(heard);
		}
		return company;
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
		auto &wave = processor.diceWave();
		unsigned drawn = 0, awaited = 0;
		for (const auto id : plan.order())
			drawn |= 1u << id.track;
		if (!data.diceAuto.load()) // else it has its own pace
			wave.meet(drawn);
		for (const auto id : plan.order())
			awaited |= wave.of(id.track).goesOn ? 0u : 1u << id.track; // what is there goes away: nobody makes room for it
		processor.edits().beginSequence();
		for (const auto id : plan.order())
		{
			awaited &= ~(1u << id.track);
			draw(id, plan, awaited);
			wave.registerOf(id.track).middle = middleOf(writtenIn(id));
			wave.thrown(id.track);
		}
		processor.edits().endSequence(series);
	}

	void NoteDice::draw(PatternId id, const DrawPlan &plan, unsigned awaited) const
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
		const auto before = TrackPattern::read(steps, grid.count(), track);
		const auto wished = processor.diceWave().of(track);
		drawing.keep(before, what);
		drawing.feel(wished.intensity);
		drawing.among(companyOf(id, plan, grid, awaited));
		if (wished.goesOn)
			drawing.vary();
		if (const int other = rules.track.load(); other != DrawRules::ALONE && !playsItself(other))
		{
			auto heard = HeardSteps::of(data, plan.heardOn(other), grid);
			if (DrumKit(processor, other).plays()) // its keys are strokes: it has a rhythm, and no notes
				for (auto &one : heard)
					one.notes = 0;
			drawing.listen(std::move(heard), static_cast<DrawBeside>(rules.beside.load()));
		}
		auto &where = processor.diceWave().registerOf(track);
		const int drawnFrom = centreOf(id, writtenIn(id), where);
		where = {id, kit.plays() ? 0 : drawnFrom};
		auto drawn = kit.plays() ? drawing.strokes(spotsOf(kit))
			: drawing.melody(MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load(), drawnFrom, lowestOf(track));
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
			phrase.notes = wished.goesOn ? PhraseEdit::carriedOn(phrase, before, drawn, pattern->steps, grid) : PhraseEdit::notesOf(pattern->steps, grid, phrase.length);
		}
		data.phrases.draw(id, std::move(phrase));
	}
}
