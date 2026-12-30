// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// What the artist turns, picks and loads while the notes ring (LIVE-CHANGES), in the whole application: its solver on its own thread, its
// scenes, its sounds. Nothing may crackle, nothing may strike louder than the sound that was there or the one that comes.
#include <random>
#include "support/stage/ChangeStage.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/reference/TestPart.h"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/dice/AssemblyDraw.h"
#include "core/modules/InstrumentBuilder.h"
#include "models/bodies/BodyKind.hpp"
#include "models/gestures/LfoTarget.hpp"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr double AT = 0.25, AFTER = 0.7;			// s, when the hand moves under the notes, and how long it is listened to
	constexpr double MOST_CLICK = 6.0, MOST_THUMP = 6.0; // dB over the sound that was there and the one that comes
	constexpr double DYING = 0.03;						// s, between the keys that are let go and the hand on the knob
	constexpr double SETTLED = 0.4;						// s after the change, from when the new sound has to be the only one
	constexpr double SILENCE = -90.0;					// dB
	int failures = 0;

	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
	}

	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("change-test"));
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		VirtualKeyboard hands{*processor};
		std::vector<int> keys{48, 55, 62};
		bool pedal = false, letGo = false; // the keys are lifted before the hand moves
		std::vector<float> last; // how it sounds as it is, once heard

		explicit Bench(const juce::String &sound)
		{
			load(sound);
			flushChanges();
			hands.settle();
		}
		void load(const juce::String &sound)
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == sound)
					return processor->edits().choosePreset(i);
			check(false, sound + " is a factory sound");
		}
		void turn(const juce::String &id, double travel) // 0 to 1
		{
			auto *knob = state.getParameter(id);
			knob->beginChangeGesture();
			knob->setValueNotifyingHost(static_cast<float>(juce::jlimit(0.0, 1.0, travel)));
			knob->endChangeGesture();
			flushChanges();
		}
		// As a menu does: the body with all that builds it, in one step of the history.
		void build(const std::function<void(const KnobWriter &)> &change)
		{
			processor->edits().changeSound([&] { change(KnobWriter(state, "m1_", &processor->knobRests())); }, 1u);
			flushChanges();
		}
		void pick(const juce::String &id, int choice) { turn(id, state.getParameter(id)->convertTo0to1(static_cast<float>(choice))); }
		double travel(const juce::String &id) { return state.getParameter(id)->getValue(); }

		std::vector<float> play(const std::function<void()> &change)
		{
			processor->releaseResources();
			processor->prepareToPlay(VirtualKeyboard::RATE, VirtualKeyboard::BLOCK);
			hands.pedal(pedal);
			hands.settle(150);
			hands.listen();
			for (const int key : keys)
				hands.down(key, 0.8f);
			const auto lift = [this]
			{
				for (const int key : keys)
					hands.up(key);
			};
			hands.live(letGo ? AT - DYING : AT);
			if (letGo)
			{
				lift();
				hands.live(DYING);
			}
			change();
			hands.live(AFTER);
			auto heard = hands.heard();
			if (!letGo)
				lift();
			hands.pedal(false);
			return heard;
		}

		// A change under the notes, against the same notes left alone, before it and after it; and at the far end of a hand that comes back.
		void hear(const juce::String &what, const std::function<void()> &change, const std::vector<float> &far = {})
		{
			const auto still = [] {};
			const auto before = last.empty() ? play(still) : last, heard = play(change);
			last = play(still);
			double when = 0.0;
			const auto either = [&](double (*measure)(const std::vector<float> &, double, double), double from, double to) { return std::max({measure(before, from, to), measure(last, from, to), far.empty() ? -200.0 : measure(far, from, to)}); };
			const double unheard = either(ChangeStage::peak, 0.0, AT) - 60.0;
			const auto over = [&](double from, double to) { const double top = ChangeStage::peak(heard, from, to); return top < unheard ? -200.0 : top - either(ChangeStage::peak, from - 0.05, to); };
			const double click = ChangeStage::crackle(heard, AT, AT + 0.4, std::max(unheard, either(ChangeStage::bend, AT - 0.05, AT + 0.4)), &when);
			const double thump = over(AT, AT + AFTER), rest = over(AT + SETTLED, AT + AFTER);
			check(click <= MOST_CLICK && thump <= MOST_THUMP && rest <= MOST_THUMP,
				  what + juce::String::formatted(": crackles %.1f dB (after %.1f ms), strikes %.1f dB, then %.1f dB", click, when, thump, rest));
		}
		double unlike(const std::vector<float> &one, const std::vector<float> &other) const // dB, what differs between two sounds, under the louder one
		{
			std::vector<float> apart(std::min(one.size(), other.size()));
			for (std::size_t i = 0; i < apart.size(); ++i)
				apart[i] = one[i] - other[i];
			return ChangeStage::peak(apart, 0.0, AT) - std::max(ChangeStage::peak(one, 0.0, AT), ChangeStage::peak(other, 0.0, AT));
		}
		// A knob taken in hand: a little, then slowly further, the solver answering on the way.
		void hearKnob(const juce::String &sound, const juce::String &id)
		{
			const double from = travel(id), way = from > 0.6 ? -1.0 : 1.0;
			hear(sound + ", " + id + ", the first touch", [&] { turn(id, from + 0.02 * way); });
			hear(sound + ", " + id + ", by hand", [&]
				 {
					 for (int i = 1; i <= 16; ++i)
					 {
						 turn(id, from + way * (0.02 + 0.28 * i / 16.0));
						 hands.live(0.012);
					 }
				 });
			hear(sound + ", " + id + ", at once", [&] { turn(id, from); });
		}
	};

	void drums()
	{
		for (const char *sound : {"Tabla", "Djembe"})
			for (const char *id : {"m1_size", "m1_tension", "m1_detune"})
			{
				Bench b(sound); // opened again each time: the first knob of a sound just loaded
				b.hearKnob(sound, id);
			}
	}

	void strings()
	{
		for (const char *id : {"m1_size", "m1_thickness", "m1_tension", "m1_body_width", "m1_body_thickness", "m1_body_depth"})
		{
			Bench b("Sitar");
			b.hearKnob("Sitar", id);
		}
	}

	void bodies()
	{
		Bench b("Piano");
		b.pedal = true;
		for (const int kind : {BodyTanpura, BodySarod, BodyGuitar, BodySitar, BodyGuzheng, BodyNone, BodyTanpura})
		{
			const auto was = b.last;
			const auto name = b.state.getParameter("m1_body_kind")->getText(b.state.getParameter("m1_body_kind")->convertTo0to1(static_cast<float>(kind)), 40);
			b.hear("a piano under its pedal, its body becomes " + name, [&] { b.build([&](const KnobWriter &knobs) { InstrumentBuilder::choose(knobs, body::KIND_ID, kind); }); });
			check(was.empty() || b.unlike(was, b.last) > -20.0, "and it sounds otherwise, " + name);
		}
	}

	void carried()
	{
		for (const char *id : {"m1_body_width", "m1_body_thickness", "m1_size", "m1_thickness"})
		{
			Bench b("Piano");
			b.build([](const KnobWriter &knobs) { InstrumentBuilder::choose(knobs, body::KIND_ID, BodyTanpura); });
			b.hands.settle();
			b.hearKnob("Piano on a tanpura", id);
		}
	}

	// The dice, their undoing, and a knob that an oscillator moves too.
	void moved()
	{
		Bench b("Sitar");
		std::mt19937 dice(7);
		for (int i = 1; i <= 4; ++i)
			b.hear("assembled at random, " + juce::String(i), [&] { b.build([&](const KnobWriter &knobs) { InstrumentBuilder::assemble(knobs, AssemblyDraw::draw(dice)); }); });
		b.hear("undone", [&] { b.processor->edits().move(false); });
		b.hear("undone again", [&] { b.processor->edits().move(false); });
		b.hear("redone", [&] { b.processor->edits().move(true); });
		Bench drum("Tabla");
		drum.pick("m1_" + juce::String(gestures::TARGET_ID), LfoSize);
		drum.turn("m1_lfo_depth", 0.3);
		drum.hands.settle();
		drum.hearKnob("Tabla whose size an oscillator moves", "m1_size");
	}

	// A knob turned there and back, faster than the solver answers; and one turned while the notes die away.
	void returning()
	{
		for (const char *sound : {"Sitar", "Tabla", "Man Singer", "Bansuri"})
			for (const char *id : {"m1_size", "m1_material"})
			{
				Bench b(sound);
				const double from = b.travel(id), to = from > 0.6 ? from - 0.4 : from + 0.4;
				b.turn(id, to);
				const auto far = b.play([] {});
				b.turn(id, from);
				b.hear(juce::String(sound) + ", " + id + ", there and back", [&]
					   {
						   for (const double travel : {to, from, to, from})
						   {
							   b.turn(id, travel);
							   b.hands.live(0.02);
						   }
					   }, far);
				b.letGo = true;
				b.last.clear();
				b.hear(juce::String(sound) + ", " + id + ", as the notes die", [&] { b.turn(id, to); });
			}
	}

	// Whatever is changed while nothing sounds stays silent, and the next note is that of the new setting.
	void silence()
	{
		Bench b("Piano");
		const auto quiet = [&](const juce::String &what, const std::function<void()> &change)
		{
			b.processor->releaseResources();
			b.processor->prepareToPlay(VirtualKeyboard::RATE, VirtualKeyboard::BLOCK);
			b.hands.settle(150);
			b.hands.listen();
			change();
			b.hands.live(0.4);
			const double level = ChangeStage::peak(b.hands.heard(), 0.0, b.hands.heardFor());
			check(level < SILENCE, what + juce::String::formatted(" in the silence: %.1f dB", level));
		};
		for (const char *sound : {"Tabla", "Didgeridoo", "Sleigh Bells", "Man Singer", "Sitar", "Piano"})
			quiet(juce::String(sound) + " is loaded", [&] { b.load(sound); });
		for (const int kind : {BodyTanpura, BodySarod, BodyNone})
			quiet("a body is chosen", [&] { b.build([&](const KnobWriter &knobs) { InstrumentBuilder::choose(knobs, body::KIND_ID, kind); }); });
		for (const char *id : {"m1_size", "m1_thickness", "m1_tension", "m1_pitch", "m1_material"})
			quiet(juce::String(id) + " is turned", [&] { b.turn(id, 0.8); });
		quiet("the module is switched off", [&] { b.pick("m1_power", 0); });
		quiet("and on again", [&] { b.pick("m1_power", 1); });
	}

	void instruments()
	{
		Bench b("Piano");
		for (const char *sound : {"Tabla", "Sitar", "Bansuri", "Sarod", "Sleigh Bells", "Piano", "Didgeridoo", "Tabla"})
			b.hear(juce::String(sound) + " is loaded under the notes", [&] { b.load(sound); });
		b.hear("undone", [&] { b.processor->edits().move(false); });
		b.hear("the module is switched off", [&] { b.pick("m1_power", 0); });
		b.hear("and on again", [&] { b.pick("m1_power", 1); });
	}
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	if (argc > 2 && juce::String(argv[1]) == "--part")
		TestPart::current().read(argv[2]);
	int place = 0;
	for (auto *one : {&drums, &strings, &bodies, &carried, &instruments, &moved, &silence, &returning})
		if (TestPart::current().holds(place++))
			one();
	std::printf(failures == 0 ? "ALL PASSED\n" : "FAILED\n");
	return failures == 0 ? 0 : 1;
}
