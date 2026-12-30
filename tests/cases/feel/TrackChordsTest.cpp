// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/feel/TrackChordsTest.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include "core/engine/Engine.h"
#include "core/feel/AttackField.h"
#include "core/modules/ParameterRegistry.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/RollSwitch.h"
#include "models/midi/Voicing.hpp"
#include "support/stage/PhraseStage.h"
#include "support/measure/AllocationTracker.h"
#include "support/render/PresetSound.h"

namespace grmtest
{
	namespace
	{
		using namespace instrument;
		constexpr double QUARTER = PhraseStage::QUARTER_SAMPLES;
		constexpr float SAME = 1e-6f;

		bool check(bool ok, const char *what)
		{
			std::printf("    [%s] %s\n", ok ? "ok" : "FAIL", what);
			return ok;
		}

		Phrase chordsOf(Phrase::Notes notes, double length)
		{
			Phrase phrase;
			phrase.enabled = phrase.chords = true;
			phrase.length = phrase.loopEnd = length;
			phrase.notes = std::move(notes);
			return phrase;
		}

		float apart(const std::vector<float> &a, const std::vector<float> &b, double from = 0.0, double to = 1e9)
		{
			float largest = 0.0f;
			const auto last = std::min({a.size(), b.size(), static_cast<std::size_t>(to * QUARTER)});
			for (auto i = static_cast<std::size_t>(from * QUARTER); i < last; ++i)
				largest = std::max(largest, std::abs(a[i] - b[i]));
			return largest;
		}

		// Two seconds of firm strokes: the others follow a phrase, not one stroke.
		void firmPhrase(AttackField &ear, int key, unsigned tracks, bool midi)
		{
			for (int i = 0; i < 10; ++i)
			{
				ear.touch(key, 1.0f, tracks, midi);
				ear.advance(static_cast<int>(0.1 * DEFAULT_SAMPLE_RATE));
				ear.touch(key, 0.0f, tracks, midi);
				ear.advance(static_cast<int>(0.1 * DEFAULT_SAMPLE_RATE));
			}
		}

		double level(const std::vector<float> &x, double from, double to)
		{
			double energy = 0.0;
			const auto first = static_cast<std::size_t>(from * QUARTER), last = std::min(x.size(), static_cast<std::size_t>(to * QUARTER));
			for (auto i = first; i < last; ++i)
				energy += static_cast<double>(x[i]) * x[i];
			return 10.0 * std::log10(energy / static_cast<double>(last - first) + 1e-30);
		}

		PhraseStage::Change voicing(Voicing mode)
		{
			return [mode](Settings &settings) { settings.values.at(std::string(ParameterRegistry::modulePrefix(0)) + "voicing") = static_cast<float>(mode); };
		}

		// A broken chord, a chord struck at once, a key struck again while it is held, one that outlasts the others.
		const Phrase::Notes PLAYED = {{0.0, 3.0, 48, 0.7f}, {0.5, 2.5, 55, 0.5f}, {1.0, 0.75, 60, 0.6f}, {1.0, 0.75, 64, 0.6f}, {2.0, 1.0, 60, 0.8f}, {2.0, 0.5, 67, 0.4f}};

		// The track is a hand: the same keys give the same sound, whatever the rule by which they share the strings.
		bool likeAHand()
		{
			bool ok = true;
			const std::pair<const char *, Voicing> cases[] = {{"Piano", Voicing::Poly}, {"Concert Flute", Voicing::Poly}, {"Concert Flute", Voicing::MonoLegato},
				{"Sarod", Voicing::WireLegato}, {"Sarod", Voicing::PerWire}, {"Sitar", Voicing::MonoLegato}, {"Didgeridoo", Voicing::Mono}};
			for (const auto &[preset, mode] : cases)
			{
				PhraseStage track(preset, true, voicing(mode)), hand(preset, true, voicing(mode));
				track.data->phrases.set({0, 0}, chordsOf(PLAYED, 4.0));
				const auto written = track.play(0.0, 4.0, 480, true), played = hand.playByHand(PLAYED, 4.0, 480);
				const float difference = apart(written, played);
				std::printf("    %s, voicing %d: %.1f dB, %.1e from the hand, %zu allocations\n", preset, static_cast<int>(mode), level(written, 0.0, 4.0), difference, track.allocations);
				ok &= level(written, 0.0, 4.0) > -80.0 && difference < SAME && track.allocations == 0;
			}
			return check(ok, "a track sounds as the hand that would play it, and allocates nothing");
		}

		bool strokes()
		{
			PhraseStage poly("Concert Flute", true, voicing(Voicing::Poly));
			auto p = chordsOf({{0.0, 2.0, 60, 0.5f}, {0.5, 2.0, 67, 0.5f}}, 4.0);
			p.drone = true;
			p.notes[0].contour = {{0.0, 0.0f}, {1.0, 6.0f}};
			p.notes[1].contour = {{0.0, 0.0f}, {1.0, -4.0f}};
			poly.data->phrases.set({0, 0}, p);
			const auto both = poly.play(0.0, 1.0, 480, true);
			bool ok = check(poly.allocations == 0 && poly.player.pitchOf(0, 60, 1.0) == 3.0 && poly.player.pitchOf(0, 67, 1.0) == -1.0 &&
				level(both, 0.6, 0.9) > -85.0, "both bends reach the playing keys without allocating");
			auto unison = p;
			unison.notes[1].note = 60;
			unison.arrange();
			poly.data->phrases.set({0, 0}, unison);
			poly.play(1.0, 0.25, 480, true);
			const int other = unison.anchor(unison.notes[1]);
			ok &= check(other != 60 && poly.allocations == 0 && other + poly.player.pitchOf(0, other, 1.25) == 58.5,
				"two lines starting on the same key can separate in polyphony");
			PhraseStage mono("Concert Flute", true, voicing(Voicing::MonoLegato));
			mono.data->phrases.set({0, 0}, p);
			mono.play(0.0, 1.0, 480);
			ok &= check(mono.player.pitchOf(0, 60, 1.0) == 3.0 && mono.player.pitchOf(0, 67, 1.0) == 0.0, "the first stroke wins in mono");
			mono.play(1.0, 1.25, 480);
			return check(mono.player.pitchOf(0, 67, 2.25) == -3.5, "a waiting stroke enters at its current pitch") && ok;
		}

		bool chord()
		{
			const Phrase::Notes three = {{0.0, 2.0, 48, 0.7f}, {0.0, 2.0, 52, 0.7f}, {0.0, 2.0, 55, 0.7f}};
			const auto played = [&](Phrase phrase, int block)
			{
				PhraseStage stage("Piano", true);
				stage.data->phrases.set({0, 0}, std::move(phrase));
				return stage.play(0.0, 4.0, block);
			};
			const auto together = played(chordsOf(three, 4.0), 480);
			auto line = chordsOf(three, 4.0);
			line.chords = false;
			std::vector<float> sum(together.size(), 0.0f);
			for (const auto &note : three)
			{
				const auto alone = played(chordsOf({note}, 4.0), 480);
				for (std::size_t i = 0; i < sum.size(); ++i)
					sum[i] += alone[i];
			}
			const double missing = level(together, 0.0, 2.0) - level(sum, 0.0, 2.0), single = level(played(line, 480), 0.0, 2.0) - level(sum, 0.0, 2.0);
			std::printf("    three keys: %+.2f dB from the sum of the three, %+.2f dB when they slide\n", missing, single);
			bool ok = check(std::abs(missing) < 1.5 && single < -2.0, "the three keys of a chord are all heard");
			ok &= check(apart(together, played(chordsOf(three, 4.0), 64)) < 1e-4f && apart(together, played(chordsOf(three, 4.0), 1777)) < 1e-4f, "the same at 64, 480 and 1777 samples a block");
			return ok;
		}

		// A string struck for the whole loop is struck again at each turn; a breath goes on.
		bool seam()
		{
			PhraseStage piano("Piano", true), flute("Concert Flute", true);
			const Phrase::Notes held = {{0.0, 4.0, 60, 0.7f}, {0.0, 4.0, 64, 0.7f}};
			piano.data->phrases.set({0, 0}, chordsOf(held, 4.0));
			flute.data->phrases.set({0, 0}, chordsOf(held, 4.0));
			const auto struck = piano.play(0.0, 12.0, 512), blown = flute.play(0.0, 12.0, 512);
			const double again = level(struck, 8.0, 8.2) - level(struck, 7.7, 7.95);
			double dip = 0.0;
			for (double q = 2.0; q < 12.0; q += 0.05)
				dip = std::min(dip, level(blown, q, q + 0.05) - level(blown, 2.0, 12.0));
			std::printf("    where the loop turns: piano %+.1f dB, flutes never below %.1f dB\n", again, dip);
			return check(again > 6.0 && dip > -9.0, "a loop strikes its strings again, and does not cut a breath");
		}

		// The artist lengthens and moves a chord while it sounds.
		bool edited()
		{
			PhraseStage stage("Concert Flute", true, voicing(Voicing::Poly)), still("Concert Flute", true, voicing(Voicing::Poly));
			const Phrase::Notes notes = {{0.0, 3.0, 48, 0.7f}, {0.0, 3.0, 55, 0.7f}};
			stage.data->phrases.set({0, 0}, chordsOf(notes, 8.0));
			still.data->phrases.set({0, 0}, chordsOf(notes, 8.0));
			auto now = stage.play(0.0, 1.0, 480), before = still.play(0.0, 1.0, 480);
			auto longer = notes;
			for (auto &note : longer)
				note = {note.start + 0.25, note.length + 1.0, note.note, note.velocity};
			stage.data->phrases.set({0, 0}, chordsOf(longer, 8.0));
			now = stage.play(1.0, 4.0, 480);
			before = still.play(1.0, 4.0, 480);
			std::printf("    %.1e while they are the same, then %.1f dB against %.1f\n", apart(now, before, 0.0, 1.9), level(now, 2.6, 2.9), level(before, 2.6, 2.9));
			return check(apart(now, before, 0.0, 1.9) < SAME && level(now, 2.6, 2.9) > level(before, 2.6, 2.9) + 2.0, "a chord that is moved or made longer while it sounds is not struck again");
		}

		// Eight keys under the hands and a chord on the track: nobody takes the strings of the other.
		bool besideAHand()
		{
			PhraseStage stage("Concert Flute", true, voicing(Voicing::Poly));
			stage.data->phrases.set({0, 0}, chordsOf({{0.0, 4.0, 60, 0.7f}, {0.0, 4.0, 64, 0.7f}, {0.0, 4.0, 67, 0.7f}}, 4.0));
			for (int k = 0; k < MAX_VOICES; ++k)
				stage.engine->noteOn(72 + k, 0.5f);
			stage.play(0.0, 1.0, 480);
			const int all = stage.engine->soundingNotes();
			int lit = 0;
			for (int slot = 0; slot < VOICE_POOL_SIZE; ++slot)
				lit += stage.engine->shown().note(0, slot) >= 0.0f;
			stage.player.stop(*stage.engine);
			for (int k = 0; k < MAX_VOICES; ++k)
				stage.engine->noteOff(72 + k);
			stage.play(0.0, 0.01, 480);
			bool still = false;
			for (int slot = 0; slot < VOICE_POOL_SIZE; ++slot)
				still |= stage.engine->shown().note(0, slot) >= 72.0f;
			std::printf("    %d notes sound, %d keys shown, the hands %s\n", all, lit, still ? "still there" : "gone");
			return check(all == MAX_VOICES + 3 && lit == all && !still, "the hands and the track share the voices without taking those of the other");
		}

		void copyPiano(Settings &settings, int target)
		{
			const std::string first = ParameterRegistry::modulePrefix(0), second = ParameterRegistry::modulePrefix(target);
			std::vector<std::pair<std::string, float>> copied;
			for (const auto &[id, value] : settings.values)
				if (id.rfind(first, 0) == 0)
					copied.emplace_back(second + id.substr(first.size()), value);
			for (const auto &[id, value] : copied)
				if (settings.values.count(id) != 0)
					settings.values[id] = value;
		}

		void secondPiano(Settings &settings) { copyPiano(settings, 1); }

		// Two pianos on the same key: the second one leaves the string of the first alone.
		bool twoTracks()
		{
			PhraseStage alone("Piano", true, secondPiano), two("Piano", true, secondPiano);
			for (auto *stage : {&alone, &two})
				stage->data->phrases.set({0, 0}, chordsOf({{0.0, 3.0, 60, 0.4f}}, 4.0));
			two.data->phrases.set({0, 1}, chordsOf({{1.0, 1.0, 60, 0.4f}}, 4.0));
			alone.play(0.0, 4.0, 480);
			two.play(0.0, 4.0, 480);
			const float moved = apart(alone.stem, two.stem);
			std::printf("    the first piano moved by %.1e, at %.1f dB\n", moved, level(alone.stem, 0.0, 3.0));
			return check(level(alone.stem, 1.0, 2.0) > -80.0 && moved < 1e-4f, "two tracks on the same key do not strike for each other");
		}

		// The octave of the keyboard, its zone and its wait are for the hands: what is written sounds as written.
		bool asWritten()
		{
			const auto set = [](const char *id, float value) { return [=](Settings &settings) { settings.values.at(std::string(ParameterRegistry::modulePrefix(0)) + id) = value; }; };
			const auto play = [](const PhraseStage::Change &change)
			{
				PhraseStage stage("Piano", true, change);
				stage.data->phrases.set({0, 0}, chordsOf(PLAYED, 4.0));
				return stage.play(0.0, 4.0, 480);
			};
			const auto plain = play({});
			return check(apart(plain, play(set("keyboard", 0.0f))) < SAME && level(plain, 0.0, 4.0) > -80.0, "a module the keyboard does not play still has its chords");
		}

		bool kept()
		{
			auto data = std::make_unique<SequencerData>(), back = std::make_unique<SequencerData>();
			auto phrase = chordsOf(PLAYED, 8.0);
			phrase.asides[0] = {PLAYED, {}, {}, true};
			data->phrases.set({1, 0}, phrase);
			phrase.chords = false;
			data->phrases.set({1, 1}, phrase);
			const auto xml = data->toXml();
			back->fromXml(*xml);
			bool ok = check(back->phrases.get({1, 0})->chords && back->phrases.get({1, 0})->asides[0].chords && !back->phrases.get({1, 1})->chords, "a session keeps which phrases play chords");
			back->fromXml(*juce::parseXML(xml->toString().replace(" chords=\"1\"", "")));
			ok &= check(!back->phrases.get({1, 0})->chords && !back->phrases.get({1, 0})->asides[0].chords, "and one that was written before them goes on sliding");

			auto &steps = data->steps({0, 0});
			steps[0].gate.store(true);
			steps[4].gate.store(true);
			const auto grid = data->trackGrid({0, 0});
			ok &= check(PhraseEdit::fromSteps(steps, grid).chords, "the notes of plain steps ring together");
			steps[0].slide.store(true);
			steps[0].hold.store(true);
			ok &= check(!PhraseEdit::fromSteps(steps, grid).chords, "those of steps that slide go on sliding");

			auto written = chordsOf(PLAYED, 8.0);
			written.arrange();
			const auto asSteps = RollSwitch::to(RollKind::Steps, &written, steps, grid);
			const auto returned = RollSwitch::to(RollKind::Piano, &asSteps, steps, grid);
			bool slid = false;
			for (int i = 0; i < grid.count(); ++i)
				slid |= steps[static_cast<std::size_t>(i)].gate.load() && steps[static_cast<std::size_t>(i)].slide.load();
			return check(!slid && returned.chords && returned.notes == written.notes, "a chord does not become a slide in the steps, and comes back whole") && ok;
		}
	}

	static void everybodyFollows(instrument::Settings &settings)
	{
		using namespace instrument;
		for (int m = 0; m < NUM_MODULES; ++m)
			for (const char *id : {feel::ON, feel::BLANK})
				settings.values.at(std::string(ParameterRegistry::modulePrefix(m)) + id) = 1.0f;
	}

	static bool feelAttacks()
	{
		using namespace instrument;
		AttackField field;
		TransportState transport;
		transport.playing = true;
		transport.ppq = 4.0;
		field.begin(transport, DEFAULT_SAMPLE_RATE);
		const int span = static_cast<int>(DEFAULT_SAMPLE_RATE / 10);
		field.advance(span);
		field.touch(60, 1.0f, 3u, true);
		field.touch(64, 0.3f, 1u, true);
		field.advance(span + 1);
		field.touch(60, 0.0f, 3u, true);
		const auto key = field.trace(1, 60);
		bool ok = check(std::abs(key.start - 0.1) < SAME && std::abs(key.quarter - 4.2) < SAME && key.end > key.start, "a routed key keeps both clocks and its lift");
		field.touch(64, 0.0f, 1u, true);
		field.touch(67, 1.0f, 1u, true);
		for (int i = 0; i < feel::HISTORY + 10; ++i)
		{
			field.touch(60, 0.4f, 1u, true);
			field.advance(span);
			field.touch(60, 0.0f, 1u, true);
		}
		int kept = 0;
		field.trail(0).visit(0.0, [&](const auto &) { ++kept; });
		ok &= check(kept == feel::HISTORY + 1 && field.trace(0, 67).end < 0.0, "busy repetitions cannot evict a held note");
		field.release(1u);
		field.advance(span * 17);
		field.trail(0).visit(field.time(), [&](const auto &) { ++kept; });
		ok &= check(kept == feel::HISTORY + 1, "a released phrase leaves no key behind");
		const auto audio = [&](double peak)
		{
			field.collect(0, {peak, peak});
			for (int i = 0; i < span; ++i)
				field.hear(i);
			field.advance(span);
		};
		audio(0.0);
		ok &= check(field.source(SEQ_TRACKS).presence() == 0.0, "a silent input measures nothing");
		audio(0.5);
		ok &= check(std::abs(field.gesture().strength - 0.5f) < 0.01f, "a half-scale transient stays close to half effort");
		field.advance(static_cast<int>(DEFAULT_SAMPLE_RATE * feel::JOIN_GAP));
		audio(1.0);
		ok &= check(field.energy() == 0.0f && field.source(SEQ_TRACKS).presence() == 1.0 && field.lift(1) > 0.0, "a short input transient carries the others even after its end");
		audio(0.0);
		const auto pair = [&]
		{
			for (int i = 0; i < span; ++i)
			{
				field.collect(0, {0.8, 0.8});
				field.collect(1, {0.25, 0.25});
				field.hear(i);
			}
			field.advance(span);
		};
		field.calibrate(0, {0.1f});
		const auto before = field.stamp();
		pair();
		ok &= check(field.stamp() == before + 1 && std::abs(field.gesture().strength - 0.25f) < 0.01f &&
			field.meter(0) > field.meter(1), "one simultaneous attack follows the strongest calibrated input, with separate raw meters");
		field.calibrate(0, {});
		pair();
		ok &= check(field.stamp() == before + 1 && field.energy() > 0.7f, "a sensitivity change on a sustained signal cannot fire an attack");
		field.listen(0);
		field.begin(transport, DEFAULT_SAMPLE_RATE);
		pair();
		ok &= check(field.energy() == 0.0f && field.meter(0) > 0.75f && !field.present(), "the input meter remains available during bypass");
		field.touch(60, 1.0f, 1u, true);
		field.advance(span);
		ok &= check(field.articulate(1, 0.8f) == 0.8f && field.trace(0, 60).start < 0.0, "bypass clears the trail and restores the written strength");

		const auto sound = [&](bool on, int block, bool midi, double onset)
		{
			PhraseStage stage("Piano", true);
			auto &ear = stage.data->feel;
			stage.engine->listen(ear);
			ear.listen(on ? AttackField::EVERYONE : 0u);
			stage.data->phrases.set({0, 0}, chordsOf({{onset, 0.5, 60, 0.8f}}, 4.0));
			ear.begin(transport, DEFAULT_SAMPLE_RATE);
			firmPhrase(ear, 67, 2u, midi);
			auto result = stage.play(0.0, onset + 0.5, block, true);
			ok &= check(stage.allocations == 0, "listening allocates nothing during playback");
			return result;
		};
		const auto direct = sound(false, 128, false, 0.25), played = sound(true, 128, true, 0.25), drawn = sound(true, 257, false, 0.25);
		ok &= check(level(played, 0.25, 0.7) > level(direct, 0.25, 0.7) + 0.5, "after a firm phrase the next written piano attack sounds firmer");
		ok &= check(apart(played, drawn) < SAME, "mouse and MIDI give the same response across block sizes");
		const auto beat = level(sound(true, 257, true, 1.0), 1.0, 1.45) - level(sound(false, 128, true, 1.0), 1.0, 1.45);
		std::printf("    Piano, one beat after a short accent: %+.2f dB RMS\n", beat);
		ok &= check(beat > 0.5, "and so does the one a beat later");
		return ok;
	}

	static bool feelContour()
	{
		using namespace instrument;
		TransportState transport;
		transport.playing = true;
		const int span = static_cast<int>(DEFAULT_SAMPLE_RATE / 10);
		PhraseStage stage("Piano", true);
		auto &data = *stage.data;
		auto &ear = data.feel;
		stage.engine->listen(ear);
		data.setKey(0, 0);
		ear.begin(transport, DEFAULT_SAMPLE_RATE);
		ear.touch(65, 1.0f, 2u, true);
		auto score = chordsOf({{0.25, 0.5, 64, 0.8f}}, 4.0);
		data.phrases.set({0, 0}, score);
		const auto audio = stage.play(0.0, 1.0, 257, true);
		const int key = ear.soundingPitch(0);
		bool ok = check(key == 65 && level(audio, 0.25, 0.7) > -100 && stage.allocations == 0,
			"a held F draws a neighbouring piano attack onto F without allocation");
		ok &= check(data.phrases.edit({0, 0}).notes.front().note == 64 && ear.trace(1, 65).key == 65,
			"neither the written E nor the live F is rewritten");
		data.setKey(3, MusicalScales::usual());
		ear.advance(span);
		const auto adapt = [&] { return stage.engine->accompanyingKey(0, 64); };
		const int changed = adapt();
		ok &= check(changed == 63 && MusicalScales::all()[data.keyScale.load()].has(changed - data.keyRoot.load()),
			"a new tonic and scale govern the very next proposal");
		ear.touch(65, 0.0f, 2u, true);
		ear.advance(20 * span);
		ok &= check(adapt() == 64, "when the phrase dies away the written key wins again");
		ear.touch(65, 1.0f, 2u, true, false);
		ear.advance(span);
		ok &= check(adapt() == 64, "a drum key has no harmonic vote");
		ear.listen(0);
		ear.begin(transport, DEFAULT_SAMPLE_RATE);
		ok &= check(adapt() == 64, "bypass keeps the source key");
		ear.listen(AttackField::EVERYONE);
		ear.begin(transport, DEFAULT_SAMPLE_RATE);
		data.setKey(0, 0);
		ear.touch(65, 1.0f, 2u, true);
		score.locked.set(NOTE_LANE);
		data.phrases.set({0, 0}, score);
		stage.play(0.0, 1.0, 128, true);
		ok &= check(ear.soundingPitch(0) < 0 && stage.allocations == 0, "a locked piano roll keeps its pitch and effort");
		ear.release(2u);
		ear.advance(20 * span);
		const auto contact = [&](float hardness)
		{
			PhraseStage hand("Sitar", true);
			auto line = chordsOf({{0.0, 0.5, 65, 0.8f}}, 4.0);
			line.notes.front().contact = hardness;
			hand.data->phrases.set({0, 0}, line);
			const auto rendered = hand.play(0.0, 0.5, 128, true);
			ok &= check(hand.allocations == 0, "contact is prepared without audio allocations");
			return rendered;
		};
		ok &= check(apart(contact(0.1f), contact(0.9f)) > SAME, "the instrument hears local hardness at equal velocity");
		const auto percussion = [&](bool listen)
		{
			PhraseStage tabla("Tabla", false, [](auto &settings)
			{
				settings.values.at(std::string(ParameterRegistry::modulePrefix(1)) + SEQ_ROUTE_ID) = 1.0f;
			});
			auto &field = tabla.data->feel;
			tabla.engine->listen(field);
			field.listen(listen ? AttackField::EVERYONE : 0u);
			field.begin(transport, DEFAULT_SAMPLE_RATE);
			firmPhrase(field, 65, 1u, true);
			tabla.data->phrases.set({0, 1}, chordsOf({{0.25, 0.25, 36, 0.8f}}, 4.0));
			auto rendered = tabla.play(0.0, 0.75, 257, true);
			ok &= check(tabla.allocations == 0 && field.soundingPitch(1) < 0, "the second drum keeps its stroke key and allocates nothing");
			return level(rendered, 0.25, 0.7);
		};
		const auto free = percussion(false), yielding = percussion(true);
		std::printf("    Second track, Tabla: %+.2f dB RMS\n", yielding - free);
		ok &= check(free > -100 && yielding > free + 0.5, "the drum on the second track goes along with the player");
		return ok;
	}

	static bool feelColour()
	{
		using namespace instrument;
		TransportState transport;
		transport.playing = true;
		const int span = static_cast<int>(DEFAULT_SAMPLE_RATE / 10);
		PhraseStage stage("Piano", true);
		auto &data = *stage.data;
		auto &ear = data.feel;
		stage.engine->listen(ear);
		data.setKey(0, 0);
		const auto start = [&]
		{
			ear.reset();
			ear.begin(transport, DEFAULT_SAMPLE_RATE);
		};
		const auto answer = [&] { return stage.engine->accompanyingKey(0, 64); };
		start();
		ear.touch(63, 1.0f, 2u, true);
		ear.advance(span);
		bool ok = check(answer() != 63, "one passing colour does not replace the scale");
		ear.touch(75, 1.0f, 2u, true);
		ear.advance(span);
		ok &= check(answer() != 63, "doubling a colour at an octave is no extra harmonic witness");
		ear.advance(span);
		ok &= check(answer() != 63, "the previous answer cannot confirm its own harmony");
		auto chord = [&](float force, bool midi)
		{
			start();
			for (int k : {63, 66, 70})
				ear.touch(k, force, 2u, midi);
			ear.advance(span);
			return answer();
		};
		ok &= check(chord(0.08f, true) != 63, "a light brush does not force the foreign chord");
		ok &= check(chord(1.0f, false) == 63 && chord(1.0f, true) == 63, "a played E flat minor colour calls the piano away from the written E");
		std::bitset<MIDI_KEY_COUNT> occupied;
		occupied.set(63);
		ok &= check(stage.engine->accompanyingKey(0, 64, occupied) != 63, "the borrowed note cannot steal a chord finger");
		start();
		for (int k : {70, 66, 63})
			ear.touch(k, 1.0f, 6u, true);
		ear.advance(span);
		ok &= check(answer() == 63 && data.keyScale.load() == 0 && data.keyRoot.load() == 0,
			"reversing a live chord leaves the answer and project key intact");
		ear.pedal(2u, true);
		for (int k : {63, 66, 70})
			ear.touch(k, 0.0f, 6u, true);
		ear.advance(span * 20);
		ok &= check(answer() == 63 && ear.trace(1, 63).end < 0.0 && ear.trace(2, 63).end >= 0.0,
			"a sustained colour outlives the other source lifting the same keys");
		ear.pedal(2u, false);
		ear.advance(1);
		ok &= check(answer() == 63, "the pedal releases the resonance without a cliff");
		ear.advance(span * 20);
		ok &= check(answer() == 64, "after release the written colour returns");
		chord(1.0f, true);
		ear.pedal(2u, true);
		ear.release(2u);
		ear.advance(span * 20);
		ok &= check(answer() == 64, "panic also clears the damper");
		const auto render = [&](int block, bool listening)
		{
			PhraseStage piano("Piano", true);
			auto &field = piano.data->feel;
			piano.engine->listen(field);
			piano.data->setKey(0, 0);
			field.listen(listening ? AttackField::EVERYONE : 0u);
			field.begin(transport, DEFAULT_SAMPLE_RATE);
			for (int k : {63, 66, 70})
				field.touch(k, 1.0f, 2u, true);
			const auto text = chordsOf({{0.25, 0.5, 64, 0.8f}}, 4.0);
			piano.data->phrases.set({0, 0}, text);
			auto sound = piano.play(0.0, 1.0, block, true);
			ok &= check(piano.allocations == 0 && piano.data->phrases.edit({0, 0}).notes.front().note == 64 &&
				(!listening || field.soundingPitch(0) == 63), "the sounding colour leaves the score intact without allocating");
			return sound;
		};
		const auto a = render(128, true), b = render(257, true);
		ok &= check(apart(a, b) < SAME && apart(a, render(128, false)) > SAME,
			"the live chord affects the rendered piano independently of block size");
		return ok;
	}

	static bool overlay()
	{
		using namespace instrument;
		auto base = chordsOf({{1.0, 1.0, 60, 0.6f}}, 4.0);
		base.paint = true;
		base.arrange();
		auto stacked = base;
		stacked.notes.push_back({1.0, 1.0, 60, 0.9f});
		stacked.arrange();
		bool ok = check(stacked.anchors.size() == 2 && stacked.anchors.front() == stacked.anchors.back(),
			"an old unison has just one playing voice even at different velocities");
		PhraseEdit::protectNotes(base, stacked);
		ok &= check(stacked.notes == base.notes, "a complete overdraw preserves the original attack");
		auto across = base;
		across.notes.push_back({0.0, 3.0, 60, 0.9f});
		across.notes.push_back({1.0, 1.0, 67, 0.8f});
		across.arrange();
		PhraseEdit::protectNotes(base, across);
		ok &= check(across.notes.size() == 4 && across.notes[0].end() == 1.0 && across.notes[1] == base.notes.front() &&
			across.notes[2].note == 67 && across.notes[3].start == 2.0, "both free ends survive around a chord");
		auto moved = across;
		moved.notes.front().length = 1.5;
		moved.arrange();
		PhraseEdit::protectNotes(across, moved);
		ok &= check(moved.notes == across.notes, "a blocked resize keeps the entire original phrase");
		auto crossing = base;
		auto &line = crossing.notes.emplace_back(base.notes.front());
		line.contour = {{0.0, -2.0f}, {1.0, 2.0f}};
		crossing.arrange();
		PhraseEdit::protectNotes(base, crossing);
		ok &= check(crossing.notes.size() == 2 && crossing.anchors[0] != crossing.anchors[1], "crossing lines have independent voices");
		return ok;
	}

	static bool feelBreath()
	{
		using namespace instrument;
		const auto render = [](bool gesture, bool locked)
		{
			PhraseStage stage("Didgeridoo", true, everybodyFollows);
			auto &data = *stage.data;
			stage.engine->listen(data.feel, &data);
			auto line = chordsOf({{0.0, 4.0, 48, 0.8f}}, 4.0);
			line.drone = true;
			line.locked.set(NOTE_LANE, locked);
			data.phrases.set({0, 0}, line);
			stage.play(0.0, 1.0, 128);
			if (gesture)
				data.feel.touch(60, 0.95f, 2u, true);
			stage.play(1.0, 2.0, 128);
			return stage.stem;
		};
		const auto rest = render(false, false);
		return check(level(rest, 0.0, 2.0) > -85.0 && apart(rest, render(true, false)) > SAME &&
			apart(render(false, true), render(true, true)) < SAME, "the breath of a held didgeridoo follows touch unless locked");
	}

	static bool feelGravity()
	{
		using namespace instrument;
		bool ok = true;
		const auto render = [&](float velocity, int block, bool writtenContact)
		{
			PhraseStage stage("Piano", true, [](Settings &settings)
			{
				everybodyFollows(settings);
				settings.values.at("m1_force") = static_cast<float>(PARAM_FORCE_MAX);
				settings.values.at("m1_hardness") = 1.0f;
			});
			auto &data = *stage.data;
			stage.engine->listen(data.feel, &data);
			auto part = chordsOf({{3.5, 0.5, 60, 0.65f}}, 4.0);
			if (writtenContact)
				part.notes.front().contact = 0.72f;
			data.phrases.set({0, 0}, part);
			for (double at = 0.0; at < 3.5; at += 0.25) // a whole phrase, all of the same touch
			{
				stage.play(at, 0.25, block);
				if (velocity > 0.0f)
					data.feel.touch(60, velocity, 2u, false);
			}
			stage.play(3.5, 0.5, block, true);
			const auto &dial = data.feel.dials[0];
			if (velocity == 0.1f)
				ok &= check(dial.playedForce.load() > 0.0f && dial.playedForce.load() < PARAM_FORCE_MAX &&
					(dial.playedHardness.load() >= 0.0f) != writtenContact, "a high anchor can yield, an explicit contact stays written");
			ok &= check(stage.allocations == 0 && data.phrases.edit({0, 0}).notes == part.notes, "no allocation or score mutation while moving the dials");
			return stage.stem;
		};
		const auto idle = render(0.0f, 128, false), soft = render(0.1f, 128, false), loud = render(0.96f, 128, false);
		const auto energy = [](const auto &samples) { return level(samples, 0.0, 0.5); };
		std::printf("    High anchors in dB RMS: rest %.2f, soft %.2f, firm %.2f\n", energy(idle), energy(soft), energy(loud));
		ok &= check(energy(soft) > -110.0 && energy(soft) < energy(idle) - 6.0 && energy(loud) > energy(soft) + 6.0,
			"a soft touch brings a loud written piano into the background");
		ok &= check(apart(soft, render(0.1f, 257, false)) < SAME, "the attack is independent of buffer size");
		render(0.1f, 128, true);
		return ok;
	}

	// Four listeners, one hand after the other: nobody follows itself, everybody hears the rest.
	static bool feelModules()
	{
		using namespace instrument;
		TransportState transport;
		transport.playing = true;
		const int span = static_cast<int>(DEFAULT_SAMPLE_RATE / 10);
		bool ok = true;
		for (int lead = 0; lead < NUM_MODULES; ++lead)
		{
			auto field = std::make_unique<AttackField>();
			field->begin(transport, DEFAULT_SAMPLE_RATE);
			field->touch(60, 1.0f, 1u << lead, true);
			field->advance(span);
			for (int t = 0; t < NUM_MODULES; ++t)
			{
				ok &= check(field->present(t) != (t == lead) && (field->articulate(t, 0.5f) != 0.5f) != (t == lead), "a hand reaches every module but its own");
				field->conduct(t, true, true);
				ok &= check((field->lift(t) == 0.0) == (t == lead), "and leaves its own at rest");
			}
			field->touch(60, 0.0f, 1u << lead, true);
			field->advance(1);
			ok &= check(!field->listener(lead).resolving() && field->listener((lead + 1) % NUM_MODULES).resolving(), "only the others hear it let go");
		}
		auto field = std::make_unique<AttackField>();
		field->listen(1u);
		field->begin(transport, DEFAULT_SAMPLE_RATE);
		field->touch(60, 1.0f, 2u, true);
		field->advance(span);
		ok &= check(field->articulate(0, 0.5f) != 0.5f && field->articulate(2, 0.5f) == 0.5f && !field->present(2) && field->motion(0.5, 2) == 0.0,
			"a module that does not follow plays its part as it is, and still leads");
		const auto stamp = field->listener(0).stamp();
		field->listen(5u);
		field->begin(transport, DEFAULT_SAMPLE_RATE);
		ok &= check(field->listener(0).stamp() == stamp && field->present(0) && !field->present(2), "one more that follows starts afresh and does not disturb the first");
		field->touch(62, 1.0f, 2u, true);
		field->advance(span);
		ok &= check(field->present(2), "it hears the next gesture");
		field->listen(4u);
		field->begin(transport, DEFAULT_SAMPLE_RATE);
		ok &= check(!field->present(0) && field->present(2) && field->articulate(0, 0.5f) == 0.5f, "one that leaves is back to its part at once");
		// Two written parts that follow each other: what each made of the other never comes back to it.
		const auto circle = [&](bool both)
		{
			auto pair = std::make_unique<AttackField>();
			pair->listen(both ? 3u : 1u);
			pair->begin(transport, DEFAULT_SAMPLE_RATE);
			float loudest = 0.0f;
			for (int i = 0; i < 400; ++i)
			{
				for (int t : {0, 1})
				{
					pair->accent(t, 0.6f);
					const auto played = pair->articulate(t, 0.6f);
					if (t == 0)
						loudest = std::max(loudest, played);
				}
				for (int k = 0; k < span; ++k)
					pair->hear(k);
				pair->advance(span);
			}
			return loudest;
		};
		ok &= check(circle(true) == circle(false) && circle(true) < 0.95f, "two parts that follow each other cannot feed back");
		return ok;
	}

	static bool feelLive()
	{
		using namespace instrument;
		bool ok = true;
		enum Scene { Empty, Off, Muted, Solo, Locked, Cancel, Drum, Preview, Stopped, Input, Layer,
			Written, WrittenChord, Halt, Overdub, Released, Quick, Dense, Chord, Spread, Reserved,
			Disconnected, Waiting, NoScene, StopInBlock, Steps, PianoRoll, DroneRoll, PaintRoll };
		const auto listen = [&](Scene scene, int block, float velocity = 0.9f)
		{
			PhraseStage stage(scene == Drum ? "Tabla" : "Piano", false, [&](Settings &settings)
			{
				if (scene != Off)
					everybodyFollows(settings);
				for (int t = 1; t < NUM_MODULES; ++t)
				{
					if (scene != Drum)
						copyPiano(settings, t);
					settings.values.at(ParameterRegistry::modulePrefix(t) + SEQ_ROUTE_ID) = t == 1 && scene == Disconnected ? 0.0f : 1.0f;
					settings.values.at(ParameterRegistry::modulePrefix(t) + "keyboard") =
						t == 1 && (scene == Layer || scene == Reserved) ? 1.0f : 0.0f;
				}
				settings.values.at(std::string("m1_") + feel::BLANK) = 0.0f; // the lead
			});
			auto &data = *stage.data;
			auto &engine = *stage.engine;
			engine.listen(data.feel, &data);
			const auto nobody = std::make_unique<Model>(*stage.model);
			for (auto &module : nobody->modules)
				module.feel = false;
			data.tracks[1].mute.store(scene == Muted);
			data.tracks[0].solo.store(scene == Solo);
			if (scene == Waiting)
				data.tracks[1].running.store(false); // requested, waiting for the bar
			if (scene == NoScene)
				stage.cue.enter(-1);
			if (scene == Steps)
				data.steps(1)[3].gate.store(true);
			if (scene == PianoRoll || scene == DroneRoll || scene == PaintRoll)
			{
				auto line = chordsOf({{1.0, 1.0, 60, 0.8f}}, 4.0);
				line.drone = scene == DroneRoll;
				line.paint = scene == PaintRoll;
				data.phrases.set({0, 1}, line);
				data.scenes[0].chosen[1].store(1); // a different, empty page is on display
			}
			if (scene == Locked)
			{
				auto line = chordsOf({}, 4.0);
				line.locked.set(NOTE_LANE);
				data.phrases.set({0, 1}, line);
			}
			TransportState transport;
			transport.playing = scene != Stopped;
			const int total = static_cast<int>(QUARTER * 2.0);
			std::array<std::vector<float>, NUM_MODULES> tracks;
			for (auto &row : tracks)
				row.resize(total);
			std::vector<float> left(total), right(total);
			AllocationTracker::begin();
			for (int cursor = 0; cursor < total; cursor += block)
			{
				const int count = std::min(block, total - cursor);
				OutputBuses buses;
				buses.mainLeft = left.data() + cursor;
				buses.mainRight = right.data() + cursor;
				for (int t = 0; t < NUM_MODULES; ++t)
					buses.placeLeft[t] = tracks[t].data() + cursor;
				if (scene == Cancel && cursor == block)
					engine.updateModel(*nobody);
				if (scene == Halt && cursor == block)
					transport.playing = false;
				if (transport.playing)
					transport.ppq = cursor / QUARTER;
				engine.beginBlock(transport);
				if (cursor == 0)
				{
					if (scene == Written)
						engine.triggerSequencerModule(0, 60, velocity);
					else if (scene == WrittenChord)
						engine.pressSequencerKey(0, 60, velocity);
					else if (scene == Preview)
						engine.ask(0, 60, velocity, {});
					else if (scene == Input)
					{
						data.feel.collect(0, {0.8, 0.8});
						for (int i = 0; i < static_cast<int>(DEFAULT_SAMPLE_RATE * feel::INPUT_WINDOW); ++i)
							data.feel.hear(i);
					}
					else
					{
						const unsigned sources = scene == Layer ? 3u : 1u;
						data.feel.touch(60, velocity, sources, true, scene != Drum);
						engine.noteOn(60, velocity, sources);
						if (scene == Chord)
							data.feel.touch(66, velocity, sources, true);
					}
				}
				if (scene == Overdub && cursor == block)
					engine.triggerSequencerModule(0, 67, 1.0f);
				if (scene == Spread && cursor == 4 * block)
				{
					data.feel.touch(66, velocity, 1u, true);
					ok &= check(data.feel.relations().heldChord() == (1u | (1u << 6)), "a spread chord still has two voices");
				}
				if ((scene == Released && cursor == 180 * block) || (scene == Quick && cursor == block))
				{
					data.feel.touch(60, 0.0f, 1u, true);
					engine.noteOff(60, -1.0f, 1u);
				}
				if (scene == Dense && cursor > 0 && (cursor / block) % 12 == 0)
					data.feel.touch(60, velocity, 1u, false);
				if (scene == StopInBlock && cursor == 0)
				{
					engine.renderRange(buses, 0, block / 2);
					data.tracks[1].running.store(false);
					engine.renderRange(buses, block / 2, count - block / 2);
				}
				else
					engine.renderRange(buses, 0, count);
				engine.endBlock();
				if (scene == StopInBlock && cursor == block)
					data.tracks[1].running.store(true);
				// Keys are heard by their sound: a listening window or two after the stroke.
				const int told = scene == Empty || scene == Input ? block * static_cast<int>(std::ceil(2.0 * feel::INPUT_WINDOW * DEFAULT_SAMPLE_RATE / block)) : 0;
				if (cursor == told && velocity > 0.5f && (scene == Input || scene == Stopped || scene == Off || scene == Empty))
				{
					ok &= check(data.feel.dials[0].playedForce.load() < 0.0f, "a direct source never acquires an automatic motion");
					ok &= check((data.feel.dials[1].playedForce.load() >= 0.0f) == (scene == Input || scene == Empty),
						"audio and MIDI move a free voice only during active playback");
				}
			}
			if (scene == Halt || scene == Cancel || scene == Stopped)
				ok &= check(!data.feel.present() && !data.feel.performing(), "stop and bypass clear the performer");
			ok &= check(AllocationTracker::end() == 0 && (scene == Layer ? data.feel.trace(1, 60).start == 0.0 : data.feel.trace(1, 60).start < 0.0),
				"live answers do not allocate or become fresh MIDI");
			return tracks;
		};
		const auto empty = listen(Empty, 128), off = listen(Off, 128), stopped = listen(Stopped, 257);
		for (int t = 1; t < NUM_MODULES; ++t)
		{
			const double direct = level(empty[t], 0.0, 2.0), bypass = level(off[t], 0.0, 2.0);
			std::printf("    Empty track %d, rolling: %+.2f dB RMS (off %+.2f), stopped %+.2f\n", t + 1, direct, bypass, level(stopped[t], 0.0, 2.0));
			ok &= check(level(empty[t], 0.0, 0.06) > -95.0 && bypass < -150.0 && level(stopped[t], 0.0, 2.0) < -150.0,
				"each unarmed instrument answers promptly, only while playing");
		}
		ok &= check(apart(empty[0], off[0]) < SAME && apart(empty[1], listen(Empty, 257)[1]) < SAME,
			"the lead stays intact and block length does not conduct the reply");
		for (auto scene : {Muted, Solo, Locked})
			ok &= check(apart(off[1], listen(scene, 128)[1]) < SAME, "mute, solo or lock prevent automatic replies");
		ok &= check(apart(empty[1], listen(Reserved, 128)[1]) < SAME, "a module that the keyboard may also play answers all the same");
		for (auto scene : {Disconnected, Waiting, NoScene, Steps, PianoRoll, DroneRoll, PaintRoll})
			ok &= check(apart(off[1], listen(scene, 257)[1]) < SAME, "only an empty, running and connected part admits a free reply");
		ok &= check(apart(listen(StopInBlock, 256)[1], listen(Halt, 128)[1]) < SAME,
			"a track stop releases the held reply at the exact boundary and restarting cannot replay the hand");
		const double drum = level(listen(Drum, 128)[1], 0.0, 2.0);
		std::printf("    Empty second Tabla track: %+.2f dB RMS\n", drum);
		ok &= check(drum > -85.0, "an empty percussion part answers too");
		ok &= check(level(listen(Preview, 257)[1], 0.0, 2.0) > -85.0 && level(listen(Input, 257)[1], 0.0, 2.0) > -85.0,
			"preview and isolated input can both wake another instrument");
		ok &= check(level(listen(Layer, 128)[2], 0.0, 2.0) > -85.0 && level(listen(Empty, 128, 0.25f)[1], 0.0, 2.0) < level(empty[1], 0.0, 2.0),
			"a layered input reaches a third instrument and the response follows touch");
		const auto written = listen(Written, 128), poly = listen(WrittenChord, 257);
		ok &= check(level(written[0], 0.0, 2.0) > -85.0 && level(poly[0], 0.0, 2.0) > -85.0 &&
			level(written[1], 0.0, 2.0) < -150.0 && level(poly[2], 0.0, 2.0) < -150.0 &&
			apart(written[1], listen(Written, 257)[1]) < SAME, "steps and rolls sound without waking the other instruments");
		ok &= check(apart(listen(Cancel, 128)[1], listen(Halt, 128)[1]) < SAME, "stop and bypass release the same reply");
		ok &= check(apart(empty[1], listen(Overdub, 128)[1]) < SAME, "a written attack cannot distract a hand in the foreground");
		const auto quick = listen(Quick, 128), released = listen(Released, 128);
		ok &= check(level(quick[1], 0.0, 1.0) > -85.0 && apart(empty[1], released[1], 1.0) > SAME,
			"a short tap keeps its attack while a long gesture releases stored energy");
		const auto dense = listen(Dense, 128), chord = listen(Chord, 128);
		ok &= check(apart(empty[2], dense[2]) < SAME && apart(empty[2], chord[2]) > SAME,
			"a compatible reply holds through repeated taps but hears a new chord");
		ok &= check(apart(empty[2], listen(Spread, 128)[2]) > SAME, "the later finger influences a reply already in flight");
		return ok;
	}

	static bool paintWave()
	{
		using namespace instrument;
		TransportState transport;
		transport.playing = true;
		auto field = std::make_unique<AttackField>();
		field->begin(transport, DEFAULT_SAMPLE_RATE);
		const auto pass = [&](double seconds, float peak = 0.0f)
		{
			const int samples = static_cast<int>(std::lround(DEFAULT_SAMPLE_RATE * seconds));
			field->collect(0, {peak, peak});
			for (int i = 0; i < samples; ++i)
				field->hear(i);
			field->advance(samples);
		};
		const auto playAgain = [&]
		{
			field->begin({}, DEFAULT_SAMPLE_RATE);
			field->begin(transport, DEFAULT_SAMPLE_RATE);
		};
		pass(0.1);
		bool ok = check(!field->stirs(0), "no wave comes from a clock alone");
		field->touch(60, 1.0f, 1u, true);
		pass(0.06);
		ok &= check(std::abs(field->motion(0.9, 0)) > 10.0 * std::abs(field->motion(0.1, 0)), "a stroke moves the head before the tail");
		// Where the line crosses its rest, a moment later: every crossing has gone from the head to the tail.
		const auto crossing = [&]
		{
			for (double share = 0.85; share > 0.15; share -= 0.002)
				if ((field->motion(share, 0) > 0.0) != (field->motion(share + 0.002, 0) > 0.0))
					return share;
			return -1.0;
		};
		pass(1.0);
		int seen = 0, back = 0;
		for (int i = 0; i < 60; ++i)
		{
			const double from = crossing();
			pass(0.02);
			const double to = crossing();
			if (from > 0.0 && to > 0.0 && std::abs(to - from) < 0.2) // the same one, no other has come in
			{
				++seen;
				back += to < from;
			}
		}
		ok &= check(seen > 20 && back == seen, "its undulations run from the head to the tail");
		ok &= check(field->motion(0.0, 0) == 0.0 && field->motion(1.0, 0) == 0.0, "neither pin moves");
		pass(40.0);
		ok &= check(!field->stirs(0), "a held key alone cannot keep it awake");
		const auto after = [&](auto &&stroke)
		{
			playAgain();
			stroke();
			pass(0.4);
			return field->motion(0.5, 0);
		};
		const double byKey = after([&] { field->touch(60, 0.8f, 1u, true); }), byMouse = after([&] { field->touch(60, 0.8f, 1u, false); });
		ok &= check(byKey != 0.0 && byKey == byMouse, "the mouse and the hand move it alike");
		for (int i = 0; i < 1000; ++i)
		{
			field->accent(i % SEQ_TRACKS, 1.0f);
			pass(0.01);
			if (!(std::abs(field->motion(0.5, 0)) <= serpent::REACH))
				return check(false, "bounded dense wave");
		}
		// The furthest a line goes in two seconds of eighths on that track, or on an input.
		const auto furthest = [&](int listener, int source, unsigned following, double influence, double heeded, bool byHand)
		{
			field->listen(following);
			playAgain();
			field->carry(source, influence);
			field->heed(listener, heeded);
			double most = 0.0;
			for (int i = 0; i < 200; ++i)
			{
				if (i % 25 == 0 && byHand)
					field->touch(60, 0.8f, 1u << source, false);
				else if (i % 25 == 0 && source < SEQ_TRACKS)
					field->accent(source, 0.8f);
				pass(0.01, source >= SEQ_TRACKS && i % 25 < 3 ? 0.6f : 0.0f);
				for (int k = 1; k < 24; ++k)
					most = std::max(most, std::abs(field->motion(k / 24.0, listener)));
			}
			field->carry(source, 1.0);
			field->heed(listener, 1.0);
			return most;
		};
		const double written = furthest(0, 0, 0u, 1.0, 1.0, false), byHand = furthest(0, 0, 0u, 1.0, 1.0, true);
		const double other = furthest(0, 1, 1u, 1.0, 1.0, false), half = furthest(0, 1, 1u, 0.5, 1.0, false), calm = furthest(0, 1, 1u, 1.0, 0.5, false);
		const double input = furthest(0, SEQ_TRACKS, 1u, 1.0, 1.0, false);
		std::printf("    semitones: its own notes %.3f, its own hand %.3f; another that it follows %.3f, half as much %.3f and %.3f, an input %.3f\n", written, byHand, other, half, calm, input);
		ok &= check(written > 2.0 && byHand > 2.0, "a line snakes over tones by the strokes of its own instrument, when nobody follows anybody");
		ok &= check(furthest(0, 1, 0u, 1.0, 1.0, false) == 0.0 && furthest(0, SEQ_TRACKS, 2u, 1.0, 1.0, false) == 0.0, "the others do not reach an instrument that leads");
		ok &= check(other > 1.0 && input > 0.5 && half > 0.0 && half < 0.9 * other && calm < 0.9 * other, "they reach one that follows, as far as both knobs say");
		ok &= check(furthest(0, 1, 1u, 0.0, 1.0, false) == 0.0 && furthest(0, 1, 1u, 1.0, 0.0, true) == 0.0 && furthest(0, SEQ_TRACKS, 1u, 0.0, 1.0, false) == 0.0, "and not at all at 0 %");
		ok &= check(std::max({written, byHand, furthest(0, 1, 1u, 2.0, 2.0, true)}) <= serpent::REACH, "never further than its reach");
		{
			// The switch turned while the line moves: what others gave goes on and dies away.
			field->listen(1u);
			playAgain();
			field->accent(1, 1.0f);
			for (int i = 0; i < 200 && std::abs(field->motion(0.5, 0)) < 0.5; ++i) // a wave crosses its rest: wait until it is away from it
				pass(0.005);
			const double before = field->motion(0.5, 0);
			field->listen(0u);
			pass(0.0005);
			std::printf("    the switch turned at %.4f semitones: %.4f after\n", before, field->motion(0.5, 0));
			ok &= check(std::abs(before) >= 0.5 && std::abs(field->motion(0.5, 0) - before) < 0.05, "the switch of Feel never makes a line jump");
			playAgain();
			field->accent(0, 0.8f);
			double lasts = 0.0;
			for (int i = 1; i <= 400; ++i)
			{
				pass(0.1);
				if (std::abs(field->motion(0.5, 0)) > 0.25)
					lasts = 0.1 * i;
			}
			std::printf("    one written stroke moves it by more than a quarter of a semitone for %.1f s\n", lasts);
			field->begin({}, DEFAULT_SAMPLE_RATE);
			pass(12.0);
			ok &= check(!field->stirs(0), "it comes to rest after Stop");
		}
		const auto render = [&](int block, bool enabled, bool locked, bool other, bool free = true, bool held = false)
		{
			PhraseStage stage("Piano", true, secondPiano);
			auto &data = *stage.data;
			stage.engine->listen(data.feel);
			data.feel.listen(enabled ? AttackField::EVERYONE : 0u);
			data.feel.begin(transport, DEFAULT_SAMPLE_RATE);
			data.setKey(0, 0);
			auto line = chordsOf({{0.0, 2.0, 60, 0.8f}}, 4.0);
			line.paint = true;
			line.notes.front().pinA = free ? 0.125 : 0.0;
			line.notes.front().pinB = free ? 0.875 : 0.0;
			line.locked.set(NOTE_LANE, locked);
			data.phrases.set({0, 0}, line);
			if (other)
			{
				auto beside = line;
				beside.notes.front().start = 0.5;
				beside.notes.front().note = 67;
				beside.locked.reset();
				data.phrases.set({0, 1}, beside);
			}
			stage.play(0.0, 1.0, block, true);
			auto heard = stage.stem;
			if (held) // the artist holds the line again while it sounds
			{
				line.notes.front().pinA = line.notes.front().pinB = 0.0;
				data.phrases.set({0, 0}, line);
			}
			stage.play(1.0, 0.5, block, true);
			heard.insert(heard.end(), stage.stem.begin(), stage.stem.end());
			ok &= check(stage.allocations == 0 && stage.player.waveOf(0, 60, 0.25) == 0.0 &&
				stage.player.waveOf(0, 60, 1.75) == 0.0 && data.phrases.edit({0, 0}).notes.front().note == 60,
				"the ringing line keeps its anchors and score without audio allocations");
			return heard;
		};
		const auto still = render(128, false, false, false, false), own = render(128, false, false, false);
		ok &= check(apart(still, own) > SAME, "a line painted with Animate is heard to move, nobody following");
		ok &= check(apart(own, render(128, false, false, true)) < SAME, "another track does not reach one that leads");
		ok &= check(apart(own, render(128, true, false, true)) > SAME, "it reaches one that follows");
		ok &= check(apart(still, render(128, false, true, false)) < SAME && apart(still, render(128, true, true, true)) < SAME, "locking the stroke leaves the original sound");
		ok &= check(apart(own, render(257, false, false, false)) < SAME, "the wave travels on sample time across block sizes");
		// Held again while it waves: no step in the sound.
		const auto released = render(128, false, false, false, true, true);
		const auto roughest = [](const std::vector<float> &x)
		{
			float most = 0.0f;
			const auto at = static_cast<std::size_t>(1.0 * QUARTER);
			for (std::size_t i = at - 256; i < std::min(x.size(), at + 4096); ++i)
				most = std::max(most, std::abs(x[i] - 2.0f * x[i - 1] + x[i - 2]));
			return most;
		};
		std::printf("    held while it waves: %.6f against %.6f untouched\n", roughest(released), roughest(own));
		ok &= check(apart(own, released) > SAME && roughest(released) < 1.3f * roughest(own), "holding a line while it sounds makes no step");
		return ok;
	}

	static bool paintHarmony()
	{
		using namespace instrument;
		PhraseStage stage("Piano", true);
		auto &data = *stage.data;
		const auto render = [&](unsigned harmonies)
		{
			auto score = chordsOf({{0.25, 0.5, 60, 0.8f}}, 4.0);
			score.paint = true;
			auto &base = score.notes.front();
			base.brush = PhraseNote::Brush::Legato;
			base.contour = {{0.0, 0.0f}, {0.5, 2.0f}};
			base.harmony = harmonies;
			data.phrases.set({0, 0}, score);
		};
		data.setKey(0, 0);
		render((1u << 3) | (1u << 5));
		const auto source = data.phrases.edit({0, 0});
		const auto &chord = source.voices().notes;
		if (!check(source.notes.size() == 1 && chord.size() == 3, "the written score has a single parent"))
			return false;
		bool ok = check(chord[1].note == 64 && chord[2].note == 67 && chord[1].contour.back().value == 1.0f,
			"the third changes size on the way from C to D in major");
		data.setKey(2, 0);
		const auto changed = data.phrases.edit({0, 0});
		ok &= check(changed.voices().notes[1].note == 66 && changed.voices().notes[2].note == 69, "a new tonic moves the whole harmony");
		data.setKey(0, MusicalScales::usual());
		const auto small = data.phrases.edit({0, 0});
		for (const auto &note : small.voices().notes)
			ok &= check(MusicalScales::all()[MusicalScales::usual()].has(note.note), "every pentatonic voice belongs to the new scale");
		data.setKey(0, 0);
		ok &= check(data.phrases.edit({0, 0}).voices().notes == chord, "restoring the scale brings back all degrees");
		const auto heard = stage.play(0.0, 1.0, 257, true);
		PhraseStage plain("Piano", true);
		auto single = source;
		single.notes.front().harmony = 0;
		plain.data->setKey(0, 0);
		plain.data->phrases.set({0, 0}, single);
		ok &= check(stage.allocations == 0 && apart(heard, plain.play(0.0, 1.0, 257, true)) > SAME,
			"linked voices reach the instrument without audio allocation");
		auto hands = chordsOf({{0.25, 0.5, 60, 0.8f}, {0.25, 0.5, 64, 0.6f}, {1.0, 0.5, SEQ_NOTE_MAX, 0.6f}}, 4.0);
		hands.paint = true;
		hands.notes.front().harmony = (1u << 3);
		hands.notes.back().harmony = (1u << 8) | (1u << 5);
		data.phrases.set({0, 0}, hands);
		const auto folded = data.phrases.edit({0, 0});
		ok &= check(folded.voices().notes.size() == 4 && folded.voices().notes[1].velocity == 0.6f &&
			folded.voices().notes.back().note < SEQ_NOTE_MAX && folded.voices().notes.back().companion,
			"a real third wins, the fifth folds under the ceiling and the octave never doubles a unison");
		return ok;
	}

	bool TrackChordsTest::run()
	{
		bool ok = likeAHand();
		ok &= feelAttacks();
		ok &= feelContour();
		ok &= feelColour();
		ok &= paintHarmony();
		ok &= paintWave();
		ok &= overlay();
		ok &= feelBreath();
		ok &= feelGravity();
		ok &= feelModules();
		ok &= feelLive();
		ok &= chord();
		ok &= strokes();
		ok &= seam();
		ok &= edited();
		ok &= besideAHand();
		ok &= twoTracks();
		ok &= asWritten();
		ok &= kept();
		return ok;
	}
}
