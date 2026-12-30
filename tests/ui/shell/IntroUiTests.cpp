// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The introduction, as the artist plays it: the song runs, the tablas are stopped, the sitar plays alone and freely. The tablas are
// launched: they come in at once, grow towards the first beat, then play what is written.
#include <cmath>
#include "support/stage/TablaDuo.hpp"
#include "support/reference/TestPart.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Alone : TablaDuo
	{
		Alone()
		{
			sparse();
			for (const int track : {DAYAN, BAYAN})
				launch(track, false);
			playing(true);
		}
		void launch(int track, bool on)
		{
			auto &one = data.tracks[static_cast<std::size_t>(track)];
			if (one.requested.load() != on)
				press(*editor, ("m" + juce::String(track + 1) + "_launch").toRawUTF8());
		}
		void launch(bool on)
		{
			for (const int track : {DAYAN, BAYAN})
				launch(track, on);
		}
		// The first tabla becomes another instrument, with its own Feel, played by its track alone.
		void wears(const char *preset)
		{
			const auto other = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("wears"));
			if (!loadInstrument(*other, preset))
				check(false, preset);
			const auto defaults = ParameterRegistry::defaults();
			const auto from = ParameterRegistry::modulePrefix(0), to = ParameterRegistry::modulePrefix(DAYAN);
			for (const auto &[id, value] : defaults.values)
				if (id.rfind(from, 0) == 0)
					if (auto *source = other->getAPVTS().getParameter(id), *target = state.getParameter(to + id.substr(from.size())); source != nullptr && target != nullptr)
						target->setValueNotifyingHost(source->getValue());
			set(state, "m3_keyboard", 0.0f);
			set(state, "m3_sequencer", 1.0f);
			set(state, "m3_feel", 1.0f);
			hands.settle(400);
		}
		bool runs() const { return data.tracks[DAYAN].running.load(); }
		// Until the bar where they start; how many strokes were heard before it, and when the first one came.
		int before(float force, double every, double &first)
		{
			const int none = struck();
			first = -1.0;
			int all = 0;
			for (double t = 0.0; t < BAR + 0.1 && !runs(); t += 0.02)
			{
				const bool strikes = force > 0.0f && std::fmod(t + 1.0e-9, every) < 0.02;
				if (strikes)
					hands.down(62, force);
				wait(0.02);
				if (strikes)
					hands.up(62);
				if (runs())
					break; // what the first beat plays is not a part of it
				all = struck() - none;
				if (all > 0 && first < 0.0)
					first = t;
			}
			return all;
		}
	};

	void comesIn(const char *picture)
	{
		Alone s;
		s.play(4.5, 0.9f, 0.125);
		check(s.struck() == 0, "while the artist plays alone, the tablas stay silent");
		s.launch(true);
		if (picture != nullptr)
		{
			s.wait(0.1);
			preview(*s.editor, picture);
		}
		double first = 0.0;
		const int entry = s.before(0.9f, 0.125, first);
		std::printf("    launched half a bar before the next one: %d strokes, the first after %.2f s\n", entry, first);
		check(entry >= 3 && first >= 0.0 && first < 0.3, "launched, they come in at once");
		check(s.runs(), "and they start on their bar, as before");
		check(s.written() == 4, "nothing is written");
		s.play(6.0, 0.0f);
		const int rest = s.strokesIn(2.0, 0.0f);
		std::printf("    settled: %d strokes in two bars, 8 are written\n", rest);
		check(std::abs(rest - 8) <= 1, "once the artist rests, the pattern alone");
	}

	void asItWasPlayed()
	{
		int entries[2];
		for (const bool strong : {false, true})
		{
			Alone s;
			s.play(4.0, strong ? 0.95f : 0.25f, strong ? 0.125 : 1.0);
			s.wait(0.05);
			s.launch(true);
			double first = 0.0;
			entries[strong ? 1 : 0] = s.before(strong ? 0.95f : 0.0f, 0.125, first);
		}
		std::printf("    after a quiet introduction %d strokes, after a strong one %d\n", entries[0], entries[1]);
		check(entries[0] >= 1 && entries[1] > entries[0] + 2, "a quiet introduction calls a few strokes, a strong one many");
	}

	void nothingHeard()
	{
		Alone s;
		s.play(2.3, 0.0f);
		s.launch(true);
		double first = 0.0;
		check(s.before(0.0f, 1.0, first) == 0 && s.runs(), "nobody has played: they start on their bar, as before");
	}

	void changesItsMind()
	{
		Alone s;
		s.play(4.2, 0.9f, 0.125);
		s.launch(true);
		s.wait(0.5);
		const int some = s.struck();
		s.launch(false);
		s.wait(0.1);
		const int then = s.struck();
		s.wait(2.5);
		std::printf("    %d strokes, launch taken back, %d a moment later, %d in the end\n", some, then, s.struck());
		check(some > 0 && s.struck() - then == 0 && !s.runs(), "the launch taken back, they stop there");
	}

	// The bayan stays stopped, and nothing is written on the first beat of the dayan.
	void oneOfTheTwo()
	{
		int beats[2];
		for (const bool heard : {false, true})
		{
			Alone s;
			s.play(4.3, heard ? 0.9f : 0.0f, 0.125);
			s.launch(DAYAN, true);
			double first = 0.0;
			const int entry = s.before(0.0f, 1.0, first);
			s.wait(0.1);
			beats[heard ? 1 : 0] = s.struck(DAYAN) - entry; // none was heard before the launch
			if (heard)
				check(entry >= 2 && s.struck(BAYAN) == 0, "one tabla launched, it comes in alone");
		}
		std::printf("    on the first beat: %d strokes after a silence, %d after an entry\n", beats[0], beats[1]);
		check(beats[0] == 0 && beats[1] == 1, "the entry lands on the first beat even if nothing is written there");
	}

	// What sounds on that track between the launch and its bar.
	void otherInstruments()
	{
		const auto sounds = [](const char *preset, float force)
		{
			Alone s;
			s.wears(preset);
			s.play(4.2, force, 0.125);
			s.launch(DAYAN, true);
			float most = 0.0f;
			for (double t = 0.0; t < 1.3 && !s.runs(); t += 0.02)
			{
				s.wait(0.02);
				if (!s.runs())
					most = std::max({most, s.processor->getModulePeakL(DAYAN), s.processor->getModulePeakR(DAYAN)});
			}
			std::printf("    %s, %s: peak %.6f before its bar\n", preset, force > 0.0f ? "after an introduction" : "nothing heard", most);
			return most;
		};
		const float quiet = sounds("Ghungroo", 0.0f);
		check(sounds("Ghungroo", 0.9f) > 1.0e-3f && quiet < 1.0e-5f, "bells that are shaken come in too");
		check(sounds("Sitar", 0.9f) < 1.0e-5f, "a melody starts on its bar, as before");
	}

	void atRest()
	{
		Alone s;
		s.play(4.0, 0.9f, 0.125);
		s.playing(false);
		s.wait(0.3);
		const int before = s.struck();
		s.launch(true);
		s.wait(1.0);
		check(s.struck() == before, "the song at rest, a launch plays nothing");
		s.playing(true);
		s.wait(0.3);
		check(s.struck() > before && s.runs(), "and Play starts the tablas with it");
	}

	// Emptied, or muted: a launch has nothing to play.
	void nothingToPlay()
	{
		for (const bool emptied : {true, false})
		{
			Alone s;
			if (emptied)
				for (const int track : {DAYAN, BAYAN})
					s.data.resetPattern(TablaDuo::of(track));
			else
				for (const int track : {DAYAN, BAYAN})
					s.data.tracks[static_cast<std::size_t>(track)].mute.store(true);
			s.play(4.2, 0.9f, 0.125);
			s.launch(true);
			double first = 0.0;
			check(s.before(0.9f, 0.125, first) == 0, emptied ? "an empty pattern does not come in" : "a muted track does not come in");
		}
	}

	void withoutFeel()
	{
		Alone s;
		for (const char *what : {"m3_feel", "m4_feel"})
			set(s.state, what, 0.0f);
		s.hands.settle(300);
		s.play(4.5, 0.9f, 0.125);
		s.launch(true);
		double first = 0.0;
		check(s.before(0.9f, 0.125, first) == 0 && s.runs(), "without Feel, a launch is what it always was");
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
	run([&] { comesIn(picture); });
	run(asItWasPlayed);
	run(nothingHeard);
	run(changesItsMind);
	run(withoutFeel);
	run(oneOfTheTwo);
	run(otherInstruments);
	run(atRest);
	run(nothingToPlay);
	std::printf("%d failure(s)\n", failures);
	return failures == 0 ? 0 : 1;
}
