// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/dice/NoteDice.h"
#include <cmath>
#include <algorithm>
#include <memory>
#include <numeric>
#include <random>
#include <utility>
#include "PluginProcessor.h"
#include "core/drums/DrumKit.h"
#include "core/sequencer/HeardSteps.h"
#include "core/dice/MelodyConstants.hpp"
#include "core/dice/MelodyDraw.h"
#include "core/modules/ModulePower.hpp"
#include "core/strings/ModuleStrings.h"
#include "core/tuning/MusicalScales.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/sung/SongText.h"
#include "core/modules/PlayerHands.h"
#include "core/modules/PlayerLinks.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/StringSetSolver.h"

namespace instrument
{
	namespace
	{
		// A hand left on the head takes from what it rings.
		std::vector<StrokeSpot> spotsOf(const DrumKit &kit, const std::array<NoteFade, MIDI_KEY_COUNT> &fades)
		{
			std::vector<StrokeSpot> spots;
			for (int pad = 0; pad < DRUM_PADS; ++pad)
				if (kit.nameOf(pad).isNotEmpty() && kit.stroke(pad).plays())
				{
					const int key = DrumKit::keyOf(pad);
					const double rate = fades[static_cast<std::size_t>(key)].rate;
					spots.push_back({key, kit.landing(pad), rate > 0.0 ? 1.0 / (rate + kit.stroke(pad).palm) : 0.0});
				}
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
		return phrase == nullptr || (!phrase->drawnRoll() && !phrase->locked[NOTE_LANE]); // a line is no melody of notes
	}

	bool NoteDice::joins(int track) const { return data.drawOf(track).joins.load(); }

	DrawPlan NoteDice::plan(const DrawPlan::Order &asked) const
	{
		return {data, asked, [this](PatternId id) { return canDraw(id); }};
	}

	DrawPlan NoteDice::one(int track) const
	{
		const auto id = data.shown(track);
		if (!canDraw(id))
			return plan({});
		DrawPlan::Order all{id};
		const auto players = PlayerLinks(processor.getAPVTS()).read();
		if (place::isModule(track) && strikes(id))
			for (int t = 0; t < NUM_MODULES; ++t)
				if (const auto other = data.shown(t); players.together(track, t) && strikes(other) && joins(t) && isFree(other) && canDraw(other))
					all.push_back(other);
		return plan(all);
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
		const auto &hand = processor.diceHand();
		std::stable_sort(all.begin(), all.end(), [&hand](PatternId a, PatternId b) { return hand.intensity(a.track) > hand.intensity(b.track); });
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
			if (t == id.track || (awaited >> t & 1u) != 0 || t == data.drawOf(id).track.load() || !data.isAudible(t) || !data.tracks[static_cast<std::size_t>(t)].requested.load() || !isOn(t) || playsItself(t))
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
		auto &hand = processor.diceHand();
		unsigned awaited = 0;
		for (const auto id : plan.order())
			awaited |= 1u << id.track; // what is there goes away: nobody makes room for it
		processor.edits().beginSequence();
		for (const auto id : plan.order())
		{
			if ((awaited >> id.track & 1u) == 0) // with another one
				continue;
			const auto together = playedWith(id, plan);
			for (const auto one : together)
				awaited &= ~(1u << one.track);
			together.size() > 1 ? drawTogether(together, plan, awaited) : draw(id, plan, awaited);
			for (const auto one : together)
				hand.registerOf(one.track).middle = middleOf(writtenIn(one));
		}
		processor.edits().endSequence(series);
	}

	bool NoteDice::strikes(PatternId id) const
	{
		return place::isModule(id.track) && DrumKit(processor, id.track).plays() && data.drawOf(id).what.load() == DrawAll;
	}

	DrawPlan::Order NoteDice::playedWith(PatternId id, const DrawPlan &plan) const
	{
		DrawPlan::Order all{id};
		if (!strikes(id))
			return all;
		const auto players = PlayerLinks(processor.getAPVTS()).read();
		for (const auto other : plan.order())
			if (place::isModule(other.track) && players.together(id.track, other.track) && strikes(other))
				all.push_back(other);
		return all;
	}

	PlayerHead NoteDice::headOf(int track) const
	{
		const DrumKit kit(processor, track);
		PlayerHead head{processor.getAPVTS().getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(track)) + "size")->load(), spotsOf(kit, processor.bodies().fades[static_cast<std::size_t>(track)]), {}};
		for (const auto &spot : head.spots)
			head.bols.push_back(PlayerHands::bolOf(kit.stroke(spot.key - FIRST_PAD_KEY).name));
		return head;
	}

	std::vector<int> NoteDice::handsTaken(PatternId id, const DrawPlan &plan, const SequencerGrid &grid, unsigned awaited) const
	{
		std::vector<int> taken(static_cast<std::size_t>(grid.count()));
		if (!place::isModule(id.track))
			return taken;
		const auto players = PlayerLinks(processor.getAPVTS()).read();
		for (int t = 0; t < NUM_MODULES; ++t)
			if (players.together(id.track, t) && (awaited >> t & 1u) == 0 && isOn(t) && DrumKit(processor, t).plays())
			{
				const auto heard = HeardSteps::of(data, plan.heardOn(t), grid);
				for (std::size_t i = 0; i < taken.size() && i < heard.size(); ++i)
					taken[i] += heard[i].struck ? 1 : 0;
			}
		return taken;
	}

	double NoteDice::secondsOf(const SequencerGrid &grid) const { return grid.quarters() * SECONDS_PER_MINUTE / std::max(1.0, static_cast<double>(data.bpm.load())); }

	NoteDice::Sheet NoteDice::open(PatternId id) const
	{
		Sheet sheet{id, data.trackGrid(id), data.phrases.enabled(id), {}, nullptr};
		if (!sheet.written)
			return sheet;
		sheet.phrase = data.phrases.edit(id);
		sheet.pattern = std::make_unique<TrackPattern>(); // a phrase, step by step
		sheet.grid.bars = juce::jlimit(1, sheet.grid.mostBars(), static_cast<int>(std::ceil(sheet.phrase.length / sheet.grid.barQuarters() - 1e-6)));
		sheet.pattern->reset(id.track);
		PhraseEdit::toSteps(sheet.phrase, sheet.pattern->steps, sheet.grid);
		return sheet;
	}

	void NoteDice::put(Sheet &sheet, std::vector<DrawnStep> drawn, DrawWhat what, const std::vector<GrooveStroke> &between) const
	{
		if (!sheet.written)
			return data.writeSteps(sheet.id, drawn);
		auto &phrase = sheet.phrase;
		if (what == DrawPitches && !phrase.notes.empty())
		{
			// The rhythm of a phrase is not on the steps: each note stays where the hand put it.
			for (auto &note : phrase.notes)
				note.note = drawn[static_cast<std::size_t>(juce::jlimit(0, sheet.grid.count() - 1, juce::roundToInt(note.start / sheet.grid.quarters())))].note;
		}
		else
		{
			if (phrase.chords) // notes that overlap ring together there: nothing slides
				for (auto &one : drawn)
					one.slide = false;
			TrackPattern::write(sheet.pattern->steps, drawn);
			const auto sung = phrase.voice ? phrase : Phrase{};
			phrase.notes = PhraseEdit::notesOf(sheet.pattern->steps, sheet.grid, phrase.length);
			const double step = sheet.grid.quarters();
			for (double start = 0.0; start < phrase.length && !between.empty(); start += sheet.grid.sceneQuarters())
				for (const auto &one : between)
					if (const double at = start + one.at * step; at < phrase.length)
					{
						PhraseNote note;
						note.start = at;
						note.length = 0.5 * step;
						note.note = one.key;
						note.velocity = one.velocity;
						phrase.notes.push_back(note);
					}
			std::stable_sort(phrase.notes.begin(), phrase.notes.end(), [](const PhraseNote &a, const PhraseNote &b) { return a.start < b.start; });
			if (phrase.voice)
				SongText::carry(sung, phrase, sheet.grid.barQuarters());
		}
		data.phrases.draw(sheet.id, std::move(phrase));
	}

	void NoteDice::draw(PatternId id, const DrawPlan &plan, unsigned awaited) const
	{
		const int track = id.track;
		const auto &rules = data.drawOf(id);
		const auto what = static_cast<DrawWhat>(rules.what.load());
		auto sheet = open(id);
		const auto &grid = sheet.grid;
		const auto &steps = sheet.written ? sheet.pattern->steps : std::as_const(data).steps(id);
		const DrumKit kit(processor, track);
		MelodyDraw drawing(grid, std::random_device{}());
		drawing.keep(TrackPattern::read(steps, grid.count(), track), what);
		drawing.feel(processor.diceHand().intensity(track));
		drawing.pace(secondsOf(grid));
		if (sheet.written)
			drawing.loosen();
		if (kit.plays())
			drawing.roll();
		drawing.among(companyOf(id, plan, grid, awaited));
		if (const int other = rules.track.load(); other != DrawRules::ALONE && !playsItself(other))
		{
			auto heard = HeardSteps::of(data, plan.heardOn(other), grid);
			if (DrumKit(processor, other).plays()) // its keys are strokes: it has a rhythm, and no notes
				for (auto &one : heard)
					one.notes = 0;
			drawing.listen(std::move(heard), static_cast<DrawBeside>(rules.beside.load()));
		}
		auto &where = processor.diceHand().registerOf(track);
		const int drawnFrom = centreOf(id, writtenIn(id), where);
		where = {id, kit.plays() ? 0 : drawnFrom};
		auto drawn = kit.plays() ? drawing.strokes(spotsOf(kit, processor.bodies().fades[static_cast<std::size_t>(track)]))
			: drawing.melody(MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())], data.keyRoot.load(), drawnFrom, lowestOf(track));
		if (kit.plays() && what != DrawPitches)
		{
			const auto taken = handsTaken(id, plan, grid, awaited);
			for (std::size_t i = 0; i < drawn.size() && i < taken.size(); ++i)
				drawn[i].gate &= taken[i] < player::HANDS;
		}
		put(sheet, std::move(drawn), what, drawing.between());
	}

	// One rhythm for them all, as long as the longest loop, then to each what falls to it.
	void NoteDice::drawTogether(const DrawPlan::Order &ids, const DrawPlan &plan, unsigned awaited) const
	{
		std::vector<Sheet> sheets;
		std::vector<PlayerHead> heads;
		double intensity = 0.0;
		for (const auto id : ids)
		{
			sheets.push_back(open(id));
			heads.push_back(headOf(id.track));
			awaited |= 1u << id.track; // they make room for each other by themselves
			intensity += processor.diceHand().intensity(id.track) / static_cast<double>(ids.size());
			processor.diceHand().registerOf(id.track) = {id, 0};
		}
		const auto &longest = *std::max_element(sheets.begin(), sheets.end(), [](const Sheet &a, const Sheet &b) { return a.grid.count() * a.grid.quarters() < b.grid.count() * b.grid.quarters(); });
		const auto grid = longest.grid;
		const PlayerHands hands(heads);
		MelodyDraw drawing(grid, std::random_device{}());
		drawing.feel(intensity);
		drawing.pace(secondsOf(grid));
		if (std::all_of(sheets.begin(), sheets.end(), [](const Sheet &one) { return one.written; }))
			drawing.loosen();
		if (std::all_of(ids.begin(), ids.end(), [this](PatternId id) { return DrumKit(processor, id.track).plays(); }))
			drawing.roll();
		drawing.among(companyOf(longest.id, plan, grid, awaited));
		const auto drawn = drawing.strokes(hands.spots());
		const auto taken = handsTaken(longest.id, plan, grid, awaited);
		for (std::size_t i = 0; i < sheets.size(); ++i)
			if (!heads[i].spots.empty())
				put(sheets[i], PlayerHands::onto(sheets[i].grid, hands.partOf(static_cast<int>(i), drawn, taken), grid), DrawAll,
					PlayerHands::onto(sheets[i].grid, hands.partOf(static_cast<int>(i), drawing.between()), grid));
	}
}
