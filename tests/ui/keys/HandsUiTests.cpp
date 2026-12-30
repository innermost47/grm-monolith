// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// What the artist does with both hands on the keyboard, message by message, and what must then be heard (PIANO-RING).
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/sequencer/SequencerPlayer.h"
#include "models/bodies/ModuleGeom.hpp"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr int CHORD[] = {48, 52, 55, 60}, MELODY[] = {72, 74, 76, 77, 79, 81, 83, 84};
	constexpr double LOW[] = {130.81, 164.81, 196.0}; // Hz: nothing of the melody is there
	constexpr double SAME = 1.5;					  // dB
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	// A factory piano on Alpha, bells on Beta: the same keys play both.
	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("hands-test"));
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		VirtualKeyboard hands{*processor};

		Bench()
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == "Piano")
					processor->edits().choosePreset(i);
			set(state, "m2_geom", static_cast<float>(GEOM_BELL));
			set(state, "m2_exciter", 0.0f);
			set(state, "m2_keyboard", 1.0f);
			set(state, "m2_out_mix", 0.1f);
			set(state, "coup_room_on", 0.0f);
			settle();
		}

		void settle()
		{
			flushChanges();
			hands.settle();
		}
		void hush() // as silent as when it was opened
		{
			processor->releaseResources();
			processor->prepareToPlay(VirtualKeyboard::RATE, VirtualKeyboard::BLOCK);
			hands.settle(300);
			hands.listen();
		}
		void chord(double held = 0.5)
		{
			for (const int key : CHORD)
				hands.down(key, 0.8f);
			hands.wait(held);
			for (const int key : CHORD)
				hands.up(key);
		}
		void melody()
		{
			hands.wait(0.1);
			for (const int key : MELODY)
				hands.tap(key, 0.6f, 0.08, 0.02);
		}
		// How much quieter the chord is, at worst, once `then` has been played after it.
		template <class Then>
		double lost(Then then)
		{
			double alone[std::size(LOW)][5]{}, worst = -200.0;
			for (const bool followed : {false, true})
			{
				hush();
				hands.pedal(pedalled);
				chord();
				if (followed)
					then();
				hands.wait(2.6 - hands.heardFor());
				hands.pedal(false);
				for (std::size_t n = 0; n < std::size(LOW); ++n)
					for (int i = 0; i < 5; ++i)
					{
						const double level = hands.tone(LOW[n], 1.4 + 0.2 * i);
						if (!followed)
							alone[n][i] = level;
						else if (alone[n][i] > -45.0) // where two strings of a key beat, there is nothing to compare
							worst = juce::jmax(worst, alone[n][i] - level);
					}
			}
			return worst;
		}
		bool pedalled = false;
	};
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Bench b;
	auto &data = b.processor->getSequencerData();

	b.pedalled = false;
	double lost = b.lost([&] { b.melody(); });
	std::printf("    the chord loses %.2f dB\n", lost);
	check(lost < SAME, "a chord that was let go rings to its end under the melody that follows, another module on the same keys");
	b.pedalled = true;
	lost = b.lost([&] { b.melody(); });
	std::printf("    the chord loses %.2f dB\n", lost);
	check(lost < SAME, "so it does under the pedal");
	b.pedalled = false;
	lost = b.lost([&]
	{
		b.hands.wait(0.05);
		for (int again = 0; again < 14; ++again)
			b.hands.tap(84, 0.5f, 0.04, 0.02);
	});
	std::printf("    the chord loses %.2f dB\n", lost);
	check(lost < SAME, "one key repeated fourteen times cuts nothing either");

	// The whole keyboard under the pedal, faster than a hand could.
	b.hush();
	b.hands.pedal(true);
	for (int key = 21; key <= 108; ++key)
		b.hands.tap(key, 0.5f, 0.01, 0.005);
	const double struck = b.hands.jump(0.0, b.hands.heardFor());
	b.hands.listen();
	b.hands.wait(1.0);
	std::printf("    largest step %.4f while the keys are struck, %.4f after them\n", struck, b.hands.jump(0.0, 1.0));
	check(b.hands.jump(0.0, 1.0) < struck && b.hands.level(0.8, 1.0) > -60.0, "a glissando over the whole keyboard rings on, without a click");
	b.hands.pedal(false);

	// The same chord and the same melody, written on the track of the piano.
	const auto written = [&](bool followed)
	{
		Phrase phrase;
		phrase.enabled = phrase.chords = true;
		phrase.length = 8.0;
		for (const int key : CHORD)
			phrase.notes.push_back({0.0, 1.0, key, 0.8f});
		if (followed)
			for (int i = 0; i < 24; ++i)
				phrase.notes.push_back({1.2 + 0.1 * i, 0.08, MELODY[i % 8], 0.6f});
		phrase.arrange();
		data.phrases.set({data.editedScene.load(), 0}, std::move(phrase));
		b.hush();
		data.isPlaying.store(true);
		b.hands.wait(3.0);
		data.isPlaying.store(false);
		std::vector<double> levels;
		for (const double hz : LOW)
			for (int i = 0; i < 4; ++i)
				levels.push_back(b.hands.tone(hz, 1.9 + 0.2 * i));
		return levels;
	};
	set(b.state, "m1_sequencer", 1.0f);
	set(b.state, "m2_sequencer", 0.0f);
	b.settle();
	const auto alone = written(false), under = written(true);
	double worst = -200.0;
	for (std::size_t i = 0; i < alone.size(); ++i)
		if (alone[i] > -45.0)
			worst = juce::jmax(worst, alone[i] - under[i]);
	std::printf("    written, the chord loses %.2f dB\n", worst);
	check(worst < SAME, "written on a track, the chord rings to its end as well");

	// What puts an end to it.
	set(b.state, "m2_out_mix", 0.0f); // the bells have the same pitches
	b.settle();
	b.hush();
	b.chord();
	b.hands.wait(0.2);
	set(b.state, "m1_power", 0.0f);
	b.settle();
	b.hands.listen();
	b.hands.wait(0.3);
	const double off = juce::jmax(b.hands.tone(LOW[0], 0.05), b.hands.tone(LOW[1], 0.05));
	std::printf("    switched off, the strings are at %.0f dB\n", off);
	check(off < -60.0, "a module that is switched off stops ringing");

	std::printf("%s\n", failures == 0 ? "ALL PASSED" : "FAILED");
	return failures == 0 ? 0 : 1;
}
