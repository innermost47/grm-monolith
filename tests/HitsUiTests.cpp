// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The strokes that Feel adds, as the artist meets them: tablas with a sparse rhythm that follow a sitar played by hand. They come as it
// rises, go as it rests, are seen, can be kept, and the score never moves by itself.
#include <cmath>
#include <set>
#include "support/SongStage.hpp"
#include "support/TestPart.h"
#include "core/DrumKit.h"
#include "core/FeelReading.h"
#include "core/LiveKeeper.h"
#include "core/PhraseEdit.h"
#include "core/PlayerLinks.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr int SITAR = 0, DAYAN = 2, BAYAN = 3;
	constexpr double BAR = 2.0; // seconds, at 120
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	using Added = std::set<std::pair<int, int>>; // 960 to a quarter, key

	struct Duo : SongStage
	{
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		Duo()
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == "Sitar and Tabla")
					processor->edits().choosePreset(i);
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const juce::String prefix("m" + juce::String(m + 1) + "_");
				set(state, prefix + "keyboard", m == SITAR ? 1.0f : 0.0f);
				set(state, prefix + "feel", m == DAYAN || m == BAYAN ? 1.0f : 0.0f);
			}
			auto timing = data.timing();
			timing.tempo = 120.0f;
			timing.meter = SequencerGrid::common;
			data.setTiming(timing);
			hands.settle(400);
			wait(0.1);
		}
		static PatternId of(int track) { return {0, track, 0}; }
		// What a hand wrote: a bar with the deep strokes on one, the answers on the other head.
		void sparse()
		{
			for (int t = 0; t < NUM_MODULES; ++t)
				data.resetPattern(of(t));
			const auto put = [&](int track, int step, int key)
			{
				auto &one = data.steps(of(track))[static_cast<std::size_t>(step)];
				one.note.store(key);
				one.velocity.store(0.7f);
				one.gate.store(true);
			};
			put(BAYAN, 0, 36);
			put(DAYAN, 4, 38);
			put(BAYAN, 8, 36);
			put(DAYAN, 12, 38);
			wait(0.05);
		}
		int struck(int module) const
		{
			int all = 0;
			for (const auto count : processor->padStrokes(module))
				all += static_cast<int>(count);
			return all;
		}
		int struck() const { return struck(DAYAN) + struck(BAYAN); }
		// Bars of music: the hand plays that hard and that fast, or rests.
		void play(double bars, float force, double every = 0.125)
		{
			for (double t = 0.0; t < bars * BAR - 1.0e-6; t += every)
			{
				if (force <= 0.0f)
				{
					wait(every);
					continue;
				}
				const int key = 60 + static_cast<int>(std::lround(t / every)) * 2 % 7;
				hands.down(key, force);
				wait(0.6 * every);
				hands.up(key);
				wait(0.4 * every);
			}
		}
		int strokesIn(double bars, float force, double every = 0.125)
		{
			const int before = struck();
			play(bars, force, every);
			return struck() - before;
		}
		Added added(int track)
		{
			Added all;
			for (const auto &one : processor->getLiveKeeper().shown(track))
				all.insert({static_cast<int>(std::lround(one.at * 960.0)), one.key});
			return all;
		}
		double fullness(int track) const { return FeelReading(state, data).effort(track).value_or(0.0); }
		std::vector<StepValues> steps(int track) const { return stepsOf(data, of(track)); }
		std::size_t written() const
		{
			std::size_t all = 0;
			for (const int track : {DAYAN, BAYAN})
				for (const auto &one : data.steps(of(track)))
					all += one.gate.load() ? 1u : 0u;
			return all;
		}
		void keep(int track)
		{
			processor->viewState().module.store(track);
			wait(0.05);
			press(*editor, ("m" + juce::String(track + 1) + "_pattern_keep").toRawUTF8());
			wait(0.05);
		}
	};

	// They come, they go, the score stays.
	void rises(const char *picture)
	{
		Duo s;
		s.sparse();
		const auto a = s.steps(DAYAN), b = s.steps(BAYAN);
		s.playing(true);
		s.play(1.0, 0.0f);
		const int rest = s.strokesIn(2.0, 0.0f);
		std::printf("    nobody plays: %d strokes in two bars, 8 are written; strokes at %.2f\n", rest, s.fullness(DAYAN));
		check(std::abs(rest - 8) <= 1, "nobody plays: what is written, and nothing else");
		s.play(4.0, 0.95f, 0.125);
		const int firm = s.strokesIn(2.0, 0.95f, 0.125);
		const double high = s.fullness(DAYAN);
		if (picture != nullptr)
		{
			preview(*s.editor, picture);
			s.processor->viewState().openTracks.store(OpenTracks::BY_HAND | 1 << DAYAN | 1 << BAYAN);
			s.wait(0.3);
			preview(*s.editor, juce::String(picture).replace(".png", "_open.png"));
		}
		const auto right = s.added(DAYAN), left = s.added(BAYAN);
		std::printf("    a firm phrase: %d strokes in two bars, strokes at %.2f; shown on the last bar: %zu and %zu\n", firm, high, right.size(), left.size());
		check(firm >= 14, "a firm phrase brings others");
		check(!right.empty(), "they are shown on the track");
		check(s.steps(DAYAN) == a && s.steps(BAYAN) == b, "and nothing is written");
		const DrumKit dayan(*s.processor, DAYAN), bayan(*s.processor, BAYAN);
		bool zones = true;
		for (const auto &one : right)
			zones &= dayan.stroke(one.second - FIRST_PAD_KEY).plays();
		for (const auto &one : left)
			zones &= bayan.stroke(one.second - FIRST_PAD_KEY).plays();
		check(zones, "each on a real place of its head");
		// The energy falls: the last come go first.
		s.play(9.0, 0.0f);
		const int down = s.strokesIn(2.0, 0.0f);
		std::printf("    long after: %d strokes in two bars, strokes at %.2f\n", down, s.fullness(DAYAN));
		check(down < firm && down <= 11, "once it has rested, the rhythm is back to what is written");
		// Off, in full flight.
		s.play(5.0, 0.95f, 0.125);
		set(s.state, "m3_feel", 0.0f);
		set(s.state, "m4_feel", 0.0f);
		s.wait(0.2);
		s.play(1.0, 0.95f);
		const int off = s.strokesIn(2.0, 0.95f);
		std::printf("    Feel off in full flight: %d strokes in two bars\n", off);
		check(std::abs(off - 8) <= 1 && s.added(DAYAN).empty(), "Feel off, the pattern is exactly itself");
	}

	// The same come back.
	void returns()
	{
		Duo s;
		s.sparse();
		set(s.state, "m3_feel_middle", 0.8f); // where its strokes stand when nobody plays harder than usual
		set(s.state, "m4_feel_middle", 0.8f);
		set(s.state, "m3_feel_max", 0.85f);
		set(s.state, "m4_feel_max", 0.85f);
		set(s.state, "feel_rest", 0.0f); // the nuance alone: the tanpura does not hold them down
		s.hands.settle(400);
		s.playing(true);
		s.play(3.0, 0.0f);
		s.wait(1.9);
		const auto first = s.added(DAYAN);
		s.play(1.0, 0.0f);
		const auto again = s.added(DAYAN);
		int same = 0;
		for (const auto &one : again)
			same += static_cast<int>(first.count(one));
		std::printf("    Middle at 80 %%: %zu strokes added a bar, %d of them the same in the next\n", first.size(), same);
		check(!first.empty() && same >= static_cast<int>(first.size()) - 2, "Middle over 50 %: a denser rhythm by itself, and the same one bar after bar");
		check(s.written() == 4, "still nothing written");

		// It pleases: a press writes it.
		s.playing(false);
		s.wait(0.1);
		const auto seen = s.added(DAYAN), low = s.added(BAYAN);
		s.keep(DAYAN);
		std::size_t between = 0, given = 0, written = 0;
		bool found = true;
		for (const int track : {DAYAN, BAYAN})
		{
			const auto &all = track == DAYAN ? seen : low;
			given += all.size();
			for (const auto &one : all)
				between += one.first % 240 != 0 ? 1u : 0u;
			const auto phrase = s.data.phrases.get(Duo::of(track));
			if (phrase == nullptr || !phrase->enabled)
				continue;
			for (const auto &note : phrase->notes)
				written += note.start < 4.0 ? 1u : 0u;
			for (const auto &one : all)
				for (double bar = 0.0; bar < phrase->length; bar += 4.0)
					found &= std::any_of(phrase->notes.begin(), phrase->notes.end(), [&](const auto &note) { return note.note == one.second && std::lround((note.start - bar) * 960.0) == one.first; });
		}
		const bool asRoll = between > 0;
		std::printf("    kept: %zu strokes, %zu between the steps; %zu in the first bar of the rolls, %zu on steps\n", given, between, written, s.written());
		check(!seen.empty() && found && (asRoll ? written == 4 + given : s.written() == 4 + given), "one press writes all that was heard, on both heads of the musician, as a roll when some stand between the steps");
		check(s.added(DAYAN).empty(), "it is a part of the score now: no longer shown as added");
		s.processor->edits().move(false);
		s.wait(0.05);
		check(s.written() == 4 && !s.data.phrases.enabled(Duo::of(DAYAN)) && !s.data.phrases.enabled(Duo::of(BAYAN)), "one undo takes all of it away, and gives the steps back");
	}

	// On a roll, three for two too, and what is kept keeps its place.
	void onRolls()
	{
		Duo s;
		s.sparse();
		for (const int track : {DAYAN, BAYAN})
		{
			auto phrase = PhraseEdit::fromSteps(s.data.steps(Duo::of(track)), s.data.trackGrid(Duo::of(track)));
			phrase.enabled = true;
			phrase.length = phrase.loopEnd = 16.0;
			phrase.notes = PhraseEdit::notesOf(s.data.steps(Duo::of(track)), s.data.trackGrid(Duo::of(track)), 16.0);
			s.data.phrases.set(Duo::of(track), phrase);
			for (const char *what : {"middle", "max"})
				set(s.state, "m" + juce::String(track + 1) + "_feel_" + what, 0.85f);
		}
		s.hands.settle(400);
		s.playing(true);
		s.play(3.9, 0.0f);
		const auto right = s.added(DAYAN), left = s.added(BAYAN);
		int threes = 0;
		bool free = true;
		for (const auto &all : {right, left})
			for (const auto &one : all)
			{
				threes += one.first % 240 != 0 ? 1 : 0;
				free &= s.steps(&all == &right ? DAYAN : BAYAN)[static_cast<std::size_t>(one.first / 240 % 16)].gate == false || one.first % 240 != 0;
			}
		std::printf("    a roll of four bars at the fullest: %zu and %zu strokes added, %d between the steps\n", right.size(), left.size(), threes);
		check(right.size() + left.size() >= 16 && free, "a roll is played round too, a stroke a beat at least");
		const auto phrase = s.data.phrases.get(Duo::of(DAYAN));
		const auto before = phrase->notes.size();
		s.playing(false);
		s.wait(0.1);
		const auto last = s.added(DAYAN);
		s.keep(DAYAN);
		check(s.data.phrases.get(Duo::of(DAYAN))->notes.size() == before + last.size(), "kept on a roll, all of them are written, three for two as well");
		s.processor->edits().move(false);
		s.wait(0.05);
		check(s.data.phrases.get(Duo::of(DAYAN))->notes.size() == before, "and one undo gives the roll back");
	}

	// A melody: passing notes in the key, in its silences.
	void melody()
	{
		Duo s;
		s.data.setKey(2, 0);
		s.sparse();
		for (const int step : {0, 8})
		{
			auto &one = s.data.steps(Duo::of(SITAR))[static_cast<std::size_t>(step)];
			one.note.store(step == 0 ? 62 : 69);
			one.velocity.store(0.7f);
			one.gate.store(true);
		}
		set(s.state, "m1_feel", 1.0f);
		set(s.state, "m1_" + juce::String(SEQ_ROUTE_ID), 1.0f);
		for (const char *what : {"m1_feel_middle", "m1_feel_max"})
			set(s.state, what, 0.85f);
		s.hands.settle(400);
		s.playing(true);
		s.play(2.0, 0.0f);
		s.wait(1.9);
		const auto notes = s.added(SITAR);
		const auto &scale = MusicalScales::all()[static_cast<std::size_t>(s.data.keyScale.load())];
		bool inKey = true, apart = true, near = true;
		for (const auto &[at, key] : notes)
		{
			inKey &= scale.has(key - 2);
			apart &= at != 0 && at != 1920;
			near &= key >= 60 && key <= 71;
			std::printf("    %.2f: %d\n", at / 960.0, key);
		}
		check(!notes.empty(), "a melody that follows gets passing notes");
		check(inKey && apart && near, "in its key, between its notes, close to them");
		check(s.steps(SITAR)[0].note == 62, "and its own stay");
	}

	// Two renderings of one project are the same, sample for sample.
	std::vector<float> rendering(bool follows)
	{
		Duo s;
		s.sparse();
		for (const char *what : {"m3_feel_middle", "m4_feel_middle"})
			set(s.state, what, 0.65f);
		if (!follows)
			for (const char *what : {"m3_feel", "m4_feel"})
				set(s.state, what, 0.0f);
		s.hands.settle(600);
		s.wait(6.0); // the drone has its level: how long the solver took is forgotten
		s.playing(true);
		s.hands.listen();
		s.play(4.0, 0.9f, 0.25);
		return s.hands.heard();
	}
	void repeats(bool follows)
	{
		const auto one = rendering(follows), other = rendering(follows);
		float apart = 0.0f, loud = 0.0f;
		for (std::size_t i = 0; i < std::min(one.size(), other.size()); ++i)
		{
			apart = std::max(apart, std::abs(one[i] - other[i]));
			loud = std::max(loud, std::abs(one[i]));
		}
		const auto begins = static_cast<double>(std::mismatch(one.begin(), one.end(), other.begin()).first - one.begin()) / VirtualKeyboard::RATE;
		std::printf("    two renderings: %.2g apart, from %.2f s of %.2f on, for a peak of %.2f\n", apart, begins, static_cast<double>(one.size()) / VirtualKeyboard::RATE, loud);
		check(one.size() == other.size() && loud > 0.01f && apart < 1.0e-6f, "a project sounds the same each time it is rendered");
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	TestPart part;
	const bool shared = argc > 2 && juce::String(argv[1]) == "--part";
	if (shared && !part.read(argv[2]))
		return 1;
	const char *picture = argc > 1 && !shared ? argv[1] : nullptr;
	int scene = 0;
	const auto run = [&](const auto &play) { if (part.holds(scene++)) play(); };
	run([&] { rises(picture); });
	run(returns);
	run(onRolls);
	run(melody);
	run([] { repeats(false); });
	run([] { repeats(true); });
	std::printf("%d failure(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
