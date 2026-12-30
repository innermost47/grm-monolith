// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A line painted with Animate, as the artist meets it: freed between two pins, moved by one of them, waving with the notes of its own instrument
// while nobody follows anybody, and saying in a few words why it rests.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/feel/AttackField.h"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "widgets/rolls/phrase/PhraseEditor.h"

using namespace grmtest::editor;

namespace
{
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("animate"));
	GrmMonolithPluginEditor editor(*processor);
	openAside(editor);
	grmtest::VirtualKeyboard hands(*processor);
	check(loadInstrument(*processor, "Sitar and Tabla"), "a sitar, its drone and the tabla");
	auto &data = processor->getSequencerData();
	auto &values = processor->getAPVTS();
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		set(values, "m" + juce::String(m + 1) + "_feel", 0.0f);
	data.clearAll();
	flushChanges();
	if (!enterRoll(editor, 0, "Paint roll"))
		return 1;
	auto *roll = named<PhraseRoll>(editor, "Phrase notes");
	const auto wait = [&](double seconds)
	{
		for (double left = seconds; left > 0.0; left -= 0.05)
		{
			hands.wait(0.05);
			frames(editor, 3);
		}
	};
	const auto read = [&] { return data.phrases.edit(data.shown(0)); };
	const auto at = [&](double t, int key) { return juce::Point<float>(roll->x(t), roll->getFrame().row(key).getCentreY()); };
	const int key = static_cast<int>(roll->getFrame().low) + 3;
	dragMouse(*roll, at(0.0, key), at(3.9, key));
	const auto drawn = read();
	if (drawn.notes.size() != 1)
	{
		check(false, "one held stroke");
		return 1;
	}
	const auto &stroke = drawn.notes.front();
	const auto on = [&](double share) { return at(stroke.start + share * stroke.length, stroke.note); };
	check(press(*roll, "Animate"), "the pencil of the wave");
	dragMouse(*roll, on(0.25), on(0.6));
	const auto freed = read();
	check(freed.flexible && std::abs(freed.notes.front().pinA - 0.25) < 0.02 && std::abs(freed.notes.front().pinB - 0.6) < 0.02, "a sweep frees the middle");
	const auto play = [&](double seconds)
	{
		double most = 0.0;
		data.isPlaying.store(true);
		for (int i = 0; i < static_cast<int>(seconds / 0.05); ++i)
		{
			wait(0.05);
			for (int k = 1; k < 12; ++k)
				most = std::max(most, std::abs(data.feel.motion(k / 12.0, 0)));
		}
		return most;
	};
	set(values, "m1_sequencer", 0.0f);
	flushChanges();
	wait(1.0);
	check(roll->said() == "Its Sequencer switch is off", "a track that does not play its instrument says so");
	const double unplayed = play(1.0);
	std::printf("    not played by its track: %.3f semitones\n", unplayed);
	check(unplayed == 0.0, "and nothing moves it");
	data.isPlaying.store(false);
	set(values, "m1_sequencer", 1.0f);
	flushChanges();
	wait(0.3);
	check(roll->said() == "Moves with Play", "stopped, the roll says when it moves");

	// One pin, the other stays.
	const auto &loose = freed.notes.front();
	dragMouse(*roll, on(loose.pinB), on(0.85));
	const auto wider = read().notes.front();
	check(wider.pinA == loose.pinA && std::abs(wider.pinB - 0.85) < 0.02 && wider.contour == stroke.contour && wider.note == stroke.note, "one pin is taken, the other stays and so does the drawing");
	check(processor->edits().move(false) && read().notes == freed.notes && processor->edits().move(true), "one undo gives it back");
	dragMouse(*roll, on(loose.pinA), on(0.1));
	const auto both = read().notes.front();
	check(both.pinB == wider.pinB && std::abs(both.pinA - 0.1) < 0.02, "and so for the other");

	// Nobody follows: its own notes move it.
	data.isPlaying.store(true);
	double furthest = 0.0;
	bool quiet = false;
	for (int i = 0; i < 30; ++i)
	{
		wait(0.05);
		for (int k = 1; k < 12; ++k)
			furthest = std::max(furthest, std::abs(data.feel.motion(k / 12.0, 0)));
		quiet |= data.feel.stirs(0) && roll->said().isEmpty();
	}
	std::printf("    the written note moves its line by %.3f semitones\n", furthest);
	check(furthest > 1.5 && quiet, "it plays: the line waves by its own notes, Feel off everywhere, and no word is left");
	hands.tap(62, 0.9f, 0.1, 0.02);
	wait(0.05);
	check(!data.feel.enabled() && data.feel.stirs(0) && data.feel.lift(0) == 0.0, "a hand on it moves it too, and no energy comes of it");

	// Why it rests, each time.
	const auto waves = read().notes;
	const auto lock = [&](bool locked)
	{
		auto now = read();
		now.locked.set(instrument::NOTE_LANE, locked);
		data.phrases.set(data.shown(0), now);
		wait(0.1);
	};
	lock(true);
	check(roll->said() == "Its notes are locked", "locked, it says so");
	lock(false);
	// Round the loop, with a stroke of the hand just before: the step there is no larger than those of the wave as it runs, within a tenth: it may turn as the wave runs fastest.
	double before = data.phrasePositions[0].load(), bend = data.feel.motion(0.5, 0), most = 0.0, turn = -1.0;
	for (int i = 0; i < 2000 && turn < 0.0; ++i)
	{
		if (i % 100 == 0)
			hands.tap(62, 0.9f, 0.01, 0.0);
		hands.wait(0.005);
		const double here = data.phrasePositions[0].load(), now = data.feel.motion(0.5, 0), step = std::abs(now - bend);
		(here < before ? turn : most) = here < before ? step : std::max(most, step);
		before = here;
		bend = now;
	}
	std::printf("    round the loop %.4f semitones in a step, %.4f elsewhere\n", turn, most);
	check(turn >= 0.0 && most > 0.0 && turn <= 1.1 * most, "the loop turns and the wave goes on without a jump");
	data.tracks[0].mute.store(true);
	flushChanges();
	wait(0.2);
	check(roll->said() == "Its track is silent", "a muted one says so");
	data.tracks[0].mute.store(false);
	const auto drum = [&](const char *name, float value) { set(values, juce::String("m1_") + name, value); };
	const float follows = values.getRawParameterValue("m1_keytrack")->load();
	drum("keytrack", 0.0f);
	flushChanges();
	wait(0.2);
	check(roll->said() == "A drum has no pitch to bend", "an instrument whose keys are strokes says that it cannot bend");
	drum("keytrack", follows);
	flushChanges();
	wait(0.2);
	check(roll->said() != "A drum has no pitch to bend", "and forgets it as it sings again");
	data.isPlaying.store(false);
	wait(0.2);
	check(roll->said() == "Moves with Play" && read().notes == waves, "stopped again, and nothing was written in the score");

	const auto saved = processor->sessionXml();
	dragMouse(*roll, on(0.5), on(0.5));
	check(!read().flexible, "a click holds it whole again");
	const bool restored = processor->restore(*saved);
	const auto again = data.phrases.edit({0, 0});
	const auto close = [](double a, double b) { return std::abs(a - b) < 1e-9; }; // the ink is rounded as it is written
	const auto same = [&](const instrument::PhraseNote &a, const instrument::PhraseNote &b)
	{ return close(a.pinA, b.pinA) && close(a.pinB, b.pinB) && close(a.start, b.start) && close(a.length, b.length) && a.note == b.note && a.contour.size() == b.contour.size(); };
	check(restored && again.flexible && again.notes.size() == waves.size() && same(again.notes.front(), waves.front()), "a project keeps its pins");

	// It is copied with its pins, and taken away while it sounds.
	frames(editor);
	roll = named<PhraseRoll>(editor, "Phrase notes");
	if (roll == nullptr)
	{
		check(false, "the roll is still in sight");
		return 1;
	}
	const auto key2 = [&](int code, int mods) { roll->keyPressed(juce::KeyPress(code, juce::ModifierKeys(mods), 0)); frames(editor); };
	const auto pinned = [&](std::size_t count)
	{
		const auto now = read();
		return now.notes.size() == count && std::all_of(now.notes.begin(), now.notes.end(), [&](const auto &n) { return close(n.pinA, waves.front().pinA) && close(n.pinB, waves.front().pinB); });
	};
	key2('A', juce::ModifierKeys::commandModifier);
	key2('D', juce::ModifierKeys::commandModifier);
	check(pinned(2), "a line is doubled with its pins");
	key2('A', juce::ModifierKeys::commandModifier);
	key2('X', juce::ModifierKeys::commandModifier);
	const bool emptied = read().notes.empty();
	key2('V', juce::ModifierKeys::commandModifier);
	check(emptied && pinned(2), "and cut and put back with them");
	const double moving = play(0.5);
	data.choose({0, 0, 1});
	wait(0.2);
	check(moving > 0.05 && std::isfinite(data.feel.motion(0.5, 0)), "another page is asked for while it waves");
	data.choose({0, 0, 0});
	wait(0.2);
	key2('A', juce::ModifierKeys::commandModifier);
	key2(juce::KeyPress::deleteKey, 0);
	if (question(editor) != nullptr)
		answer(editor);
	wait(0.5);
	check(read().notes.empty() && roll->said().isEmpty(), "its last note is taken away while it waves, and no word stays behind");
	std::printf("%d failure(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
