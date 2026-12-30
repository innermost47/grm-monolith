// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The rhythms of the dice, as the artist throws them on real drums: on a roll, where three may share the time of two, on steps, in odd
// meters, over what a hand wrote.
#include <cmath>
#include "support/stage/SongStage.hpp"
#include "core/rolls/PhraseEdit.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr int DAYAN = 2, BAYAN = 3, THROWS = 40;
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Kit : SongStage
	{
		Kit()
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == "Sitar and Tabla")
					processor->edits().choosePreset(i);
			hands.settle(300);
			wait(0.05);
			showView(*processor, *editor, MainView::Overview);
			wait(0.05);
		}
		static PatternId of(int track) { return {0, track, 0}; }
		void click(const juce::String &name) { press(*editor, name.toRawUTF8()); wait(0.03); }
		void dice(int track)
		{
			processor->viewState().module.store(track);
			wait(0.03);
			click("m" + juce::String(track + 1) + "_pattern_dice");
		}
		// The track becomes a roll of that many bars, that chance may write or that a hand has written.
		void roll(int track, int bars, bool mine)
		{
			data.resetPattern(of(track));
			auto phrase = PhraseEdit::fromSteps(data.steps(of(track)), data.trackGrid(of(track)));
			phrase.enabled = true;
			phrase.diced = !mine;
			phrase.length = phrase.loopEnd = bars * data.trackGrid(of(track)).barQuarters();
			phrase.notes.clear();
			if (mine)
				phrase.notes = {{0.0, 0.5, 36, 0.8f}, {1.5, 0.5, 38, 0.6f}};
			data.phrases.set(of(track), phrase);
			wait(0.03);
		}
		Phrase::Notes notes(int track) const
		{
			const auto phrase = data.phrases.get(of(track));
			return phrase == nullptr ? Phrase::Notes{} : phrase->notes;
		}
	};

	bool onStep(double quarters, double step) { return std::abs(quarters / step - std::round(quarters / step)) < 1.0e-6; }
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Kit s;
	auto &data = s.data;

	// On rolls of four bars: the base comes back, three share the time of two now and then.
	s.roll(DAYAN, 4, false);
	s.roll(BAYAN, 4, false);
	int threes = 0, rolls = 0, returning = 0, sounding = 0;
	bool whole = true, inside = true, starts = true;
	for (int i = 0; i < THROWS; ++i)
	{
		s.dice(i % 2 == 0 ? DAYAN : BAYAN);
		int between = 0;
		std::vector<double> struck; // by the two hands
		std::array<int, 2> bars{}; // strokes of the first bar on a step, and those that are there again in the second
		bool first = false;
		for (const int track : {DAYAN, BAYAN})
		{
			const auto notes = s.notes(track);
			for (const auto &one : notes)
			{
				struck.push_back(one.start);
				inside &= one.start >= 0.0 && one.start < 16.0 && one.length > 0.0 && one.velocity > 0.0f && one.velocity <= 1.0f;
				first |= one.start == 0.0;
				if (!onStep(one.start, 0.25))
				{
					between += onStep(one.start, 0.125) ? 0 : 1;
					whole &= onStep(one.start, 1.0 / 3.0) || onStep(one.start, 1.0 / 6.0) || onStep(one.start, 0.125);
				}
				else if (one.start < 4.0)
				{
					++bars[0];
					bars[1] += std::any_of(notes.begin(), notes.end(), [&](const PhraseNote &other) { return std::abs(other.start - one.start - 4.0) < 1.0e-6 && other.note == one.note; }) ? 1 : 0;
				}
			}
			sounding += static_cast<int>(notes.size());
		}
		starts &= first;
		std::sort(struck.begin(), struck.end());
		bool here = false;
		for (std::size_t k = 0; k + 3 < struck.size(); ++k) // four in half a beat, that fall on a beat
			here |= std::abs(struck[k + 3] - struck[k] - 0.375) < 1.0e-6 && onStep(struck[k + 3] + 0.125, 1.0);
		rolls += here ? 1 : 0;
		threes += between > 0 ? 1 : 0;
		returning += bars[1] >= 0.8 * bars[0] ? 1 : 0;
	}
	std::printf("    %.1f strokes a bar for the two hands; three for two in %d throws of %d; the bar comes back in %d\n", sounding / (4.0 * THROWS), threes, THROWS, returning);
	check(inside && starts, "a rhythm starts on the first beat and stays in its loop");
	check(threes >= 3 && threes < THROWS, "three for two in some of them, not in all");
	check(whole, "exactly in three, on the beat or on half of it, or in thirty-seconds");
	std::printf("    a roll of thirty-seconds in %d throws\n", rolls);
	check(rolls >= 3 && rolls < THROWS, "and rolls that lead to a beat, in some of them too");
	check(returning > THROWS * 9 / 10, "what makes the rhythm comes back in the next bar");

	const auto before = s.notes(DAYAN), low = s.notes(BAYAN);
	s.dice(DAYAN);
	const bool other = s.notes(DAYAN) != before;
	s.processor->edits().move(false);
	s.wait(0.05);
	check(other && s.notes(DAYAN) == before && s.notes(BAYAN) == low, "one undo gives the rhythm before back, on both heads");
	s.processor->edits().move(true);
	s.wait(0.05);

	// It is heard, triplets and all, round its loop.
	s.click("Play");
	s.wait(1.0);
	check(data.isPlaying.load() || data.hostPlaying.load(), "it plays");
	s.dice(DAYAN);
	s.wait(0.5);
	check(!s.notes(DAYAN).empty(), "thrown again while it plays");
	s.click("Play");

	// What a hand wrote is its own.
	s.roll(DAYAN, 2, true);
	const auto mine = s.notes(DAYAN);
	for (int i = 0; i < 5; ++i)
		s.click("random_all");
	check(s.notes(DAYAN) == mine, "the dice of the sequencer never touch a roll that a hand wrote");

	// On steps, and in odd meters.
	for (const int meter : {304, 504, 708, 1008})
	{
		auto timing = data.timing();
		timing.meter = meter;
		data.setTiming(timing);
		s.wait(0.05);
		bool all = true;
		for (int i = 0; i < 6; ++i)
		{
			data.resetPattern(Kit::of(DAYAN));
			data.resetPattern(Kit::of(BAYAN));
			s.dice(DAYAN);
			const auto &a = std::as_const(data).steps(Kit::of(DAYAN)), &b = std::as_const(data).steps(Kit::of(BAYAN));
			all &= a[0].gate || b[0].gate;
			const int count = data.trackGrid(Kit::of(DAYAN)).count();
			for (int step = count; step < SEQ_CAPACITY; ++step)
				all &= !a[static_cast<std::size_t>(step)].gate;
		}
		std::printf("    %d/%d\n", meter / 100, meter % 100);
		check(all, "a rhythm of its own, from its first beat to its last step");
	}
	std::printf("%d failure(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
