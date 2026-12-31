// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/midi/TouchConstants.hpp"
#include "core/player/BreathConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/LipWheels.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/ReedConstants.hpp"
#include "core/winds/ReedKnobs.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/window/ViewState.hpp"
#include "support/stage/EditorHarness.hpp"
#include "models/winds/Breathing.hpp"
#include "widgets/bodies/BodyView.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/knobs/ParamSwitch.h"
#include <cstdio>
#include <memory>

// The page where a flute is made and blown, and the wheel of a keyboard that blows it, in the real window.
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	const juce::String PREFIX = "m1_";
	constexpr int NOTE = 69, BLOCK = 512;
	constexpr double RATE = 48000.0;

	class Bench
	{
	public:
		juce::File folder = juce::File::createTempFile("grm-blow");
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		GrmMonolithPluginEditor editor{*processor};
		double brightness = 0.0; // dB, of the last sound heard: its slope over itself

		Bench() { openAside(editor); }
		~Bench() { folder.deleteRecursively(); }
		void turn(const juce::String &suffix, float value) { set(processor->getAPVTS(), PREFIX + suffix, value); }
		float value(const juce::String &suffix) { return processor->getAPVTS().getRawParameterValue(PREFIX + suffix)->load(); }
		// The page of the flute, wherever the window was.
		bool page(const char *name = "Blow")
		{
			flushChanges();
			showView(*processor, editor, MainView::Focus, 0);
			return turnTo(editor, name);
		}
		void pipe(int flute)
		{
			turn("geom", GEOM_OPEN_TUBE);
			turn("exciter", ExciterBlow);
			turn("keytrack", 1.0f);
			turn(flutes::PARAMETER, static_cast<float>(flute));
			flushChanges();
		}
		// What comes out over `blocks`, the message first.
		double hear(int blocks, const juce::MidiMessage *first = nullptr)
		{
			juce::AudioBuffer<float> audio(juce::jmax(2, processor->getTotalNumOutputChannels()), BLOCK);
			double sum = 0.0, steps = 0.0, last = 0.0;
			for (int i = 0; i < blocks; ++i)
			{
				juce::MidiBuffer midi;
				if (i == 0 && first != nullptr)
					midi.addEvent(*first, 0);
				audio.clear();
				processor->processBlock(audio, midi);
				if (i >= blocks / 2)
				{
					sum += std::pow(audio.getRMSLevel(0, 0, BLOCK), 2.0);
					for (int n = 0; n < BLOCK; ++n)
					{
						const double now = audio.getSample(0, n);
						steps += (now - last) * (now - last) / BLOCK;
						last = now;
					}
				}
				if (i % 8 == 0)
					juce::Thread::sleep(1); // the solver answers on its own thread
			}
			brightness = 10.0 * std::log10(steps / (sum + 1e-30) + 1e-30);
			return 10.0 * std::log10(sum / (blocks - blocks / 2) + 1e-30);
		}
	};

	int choosesAFlute()
	{
		Bench b;
		b.pipe(FluteFree);
		if (!b.page())
			return missing(__LINE__);
		auto *flute = control<ParamMenu>(b.editor, PREFIX + flutes::PARAMETER);
		auto *wheel = control<ParamMenu>(b.editor, PREFIX + flutes::WHEEL_ID);
		if (flute == nullptr || wheel == nullptr)
			return missing(__LINE__);
		int bad = !held(!wheel->isEnabled(), __LINE__); // bellows have no wheel
		preview(b.editor, "build/claude/cap/blow-organ.png");

		flute->choose(FluteNey);
		flushChanges();
		const auto &ney = flutes::SPECS[FluteNey].jet;
		for (const auto &knob : flutes::JET)
		{
			auto *dial = reach<ParamKnob>(b.editor, PREFIX + knob.id);
			bad += !held(dial != nullptr && std::abs(b.value(knob.id) - ney.*knob.value * knob.shown) < 1e-3 * knob.most, __LINE__);
		}
		bad += !held(wheel->isEnabled() && b.value(flutes::WHEEL_ID) == 1.0f && b.value(flutes::SLIDE.id) == 10.0f, __LINE__);
		bad += !held(reach<ParamKnob>(b.editor, PREFIX + flutes::SLIDE.id) != nullptr, __LINE__);
		preview(b.editor, "build/claude/cap/blow-ney.png");

		// One step of the history, however many knobs it turned.
		b.processor->edits().move(false);
		flushChanges();
		bad += !held(b.value(flutes::PARAMETER) == FluteFree && std::abs(b.value("jet_length") - 8.0f) < 1e-2f, __LINE__);
		b.processor->edits().move(true);
		flushChanges();
		return bad + !held(b.value(flutes::PARAMETER) == FluteNey && std::abs(b.value("jet_length") - 11.0f) < 1e-2f, __LINE__);
	}

	int showsWhatIsHeard()
	{
		Bench b;
		b.pipe(FluteBansuri);
		if (!b.page())
			return missing(__LINE__);
		b.turn(flutes::VIBRATO_ID, 0.0f);
		flushChanges();
		int bad = !held(reach<ParamKnob>(b.editor, PREFIX + flutes::PLAY[2].id) == nullptr, __LINE__); // a vibrato that is not there has no rate
		b.turn(flutes::VIBRATO_ID, 20.0f);
		flushChanges();
		bad += !held(reach<ParamKnob>(b.editor, PREFIX + flutes::PLAY[2].id) != nullptr, __LINE__);
		preview(b.editor, "build/claude/cap/blow-vibrato.png");

		b.processor->viewState().sequencer.store(false); // room for every knob
		showView(*b.processor, b.editor, MainView::Overview);
		bad += !held(control<ParamKnob>(b.editor, PREFIX + flutes::PLAY[0].id) != nullptr, __LINE__); // the lips are on the card
		preview(b.editor, "build/claude/cap/blow-card.png");
		b.turn("exciter", ExciterStrike);
		flushChanges();
		bad += !held(control<ParamKnob>(b.editor, PREFIX + flutes::PLAY[0].id) == nullptr, __LINE__); // and leave with the flute
		showView(*b.processor, b.editor, MainView::Focus, 0);
		return bad + !held(awaitButton(b.editor, "Blow") == nullptr, __LINE__);
	}

	int keyboardBlows()
	{
		Bench b;
		b.processor->prepareToPlay(RATE, BLOCK);
		if (!loadInstrument(*b.processor, "Bansuri"))
			return missing(__LINE__);
		flushChanges();
		b.turn("breathing", EndlessBreath);
		for (const auto &[id, travel] : {std::pair{"coup_room", 0.0f}, std::pair{"coup_furnish", 1.0f}}) // a silence is heard in a small furnished room
			b.processor->getAPVTS().getParameter(id)->setValueNotifyingHost(travel);
		b.turn(flutes::WHEEL_ID, 1.0f);
		flushChanges();
		for (int i = 0; i < 40; ++i) // the sound is ready, and what was there has gone
		{
			b.hear(2);
			juce::Thread::sleep(20);
		}
		const auto on = juce::MidiMessage::noteOn(1, NOTE, static_cast<juce::uint8>(80)), up = juce::MidiMessage::controllerEvent(1, 1, 100), down = juce::MidiMessage::controllerEvent(1, 1, 0),
				   none = juce::MidiMessage::controllerEvent(1, 2, 0), half = juce::MidiMessage::controllerEvent(1, 2, 64);
		const double usual = b.hear(120, &on), hard = b.hear(120, &up), rested = b.hear(120, &down), silent = b.hear(240, &none), again = b.hear(160, &half);
		std::printf("  wheel: %.1f dB, %.1f pushed, %.1f back; breath controller: %.1f at nothing, %.1f at the half\n", usual, hard, rested, silent, again);
		return !held(usual > -70.0 && hard > usual + 3.0 && rested < usual - 1.0 && rested > usual - 8.0, __LINE__) + !held(silent < usual - 20.0 && std::abs(again - rested) < 2.0, __LINE__); // brought back down, the wheel leaves a calm note
	}

	int choosesAReed()
	{
		Bench b;
		b.processor->prepareToPlay(RATE, BLOCK);
		b.pipe(FluteFree);
		b.turn("geom", GEOM_CLOSED_TUBE);
		b.turn("exciter", ExciterReed);
		flushChanges();
		if (!b.page("Reed"))
			return missing(__LINE__);
		auto *made = control<ParamMenu>(b.editor, PREFIX + reeds::PARAMETER);
		auto *wheel = control<ParamMenu>(b.editor, PREFIX + reeds::WHEEL_ID);
		if (made == nullptr || wheel == nullptr)
			return missing(__LINE__);
		int bad = !held(!wheel->isEnabled() && reach<ParamKnob>(b.editor, PREFIX + reeds::REED[0].id) == nullptr, __LINE__); // the plain reed has none of it
		const float before = b.value("size");

		made->choose(ReedDuduk);
		flushChanges();
		for (const auto &knob : reeds::REED)
			bad += !held(reach<ParamKnob>(b.editor, PREFIX + knob.id) != nullptr && std::abs(b.value(knob.id) - reeds::SPECS[ReedDuduk].reed.*knob.value * knob.shown) < 1e-3 * knob.most, __LINE__);
		bad += !held(wheel->isEnabled() && b.value("geom") == static_cast<float>(GEOM_CLOSED_TUBE), __LINE__);
		preview(b.editor, "build/claude/cap/reed-duduk.png");

		b.processor->edits().move(false); // one step, however many knobs it turned
		flushChanges();
		bad += !held(b.value(reeds::PARAMETER) == ReedPlain && std::abs(b.value("size") - before) < 1e-3f, __LINE__);
		b.processor->edits().move(true);
		flushChanges();
		bad += !held(b.value(reeds::PARAMETER) == ReedDuduk, __LINE__);

		wheel = control<ParamMenu>(b.editor, PREFIX + reeds::WHEEL_ID); // the page was made again
		if (wheel == nullptr)
			return missing(__LINE__);
		wheel->choose(reeds::Brightness); // the lips give the reed room: brighter, hardly louder, and back
		flushChanges();
		const auto on = juce::MidiMessage::noteOn(1, 60, 0.7f), up = juce::MidiMessage::controllerEvent(1, 1, 127), down = juce::MidiMessage::controllerEvent(1, 1, 0);
		const double loud = b.hear(160, &on), rest = b.brightness, freed = b.hear(160, &up), bright = b.brightness, back = b.hear(160, &down);
		std::printf("  duduk: %.1f dB, highs %.1f; %.1f dB, highs %.1f with the wheel; %.1f dB, highs %.1f back\n", loud, rest, freed, bright, back, b.brightness);
		bad += !held(bright > rest + 0.3 && std::abs(freed - loud) < 3.0 && b.brightness < bright - 0.3, __LINE__); // how much: ReedBrightnessTest

		b.processor->viewState().sequencer.store(false);
		showView(*b.processor, b.editor, MainView::Overview);
		bad += !held(control<ParamMenu>(b.editor, PREFIX + reeds::PARAMETER) != nullptr, __LINE__); // on the card as well
		preview(b.editor, "build/claude/cap/reed-card.png");
		return bad;
	}

	int losesItsHoles()
	{
		Bench b;
		b.pipe(FluteBansuri);
		if (!b.page())
			return missing(__LINE__);
		auto *natural = control<ParamSwitch>(b.editor, PREFIX + flutes::NATURAL_ID), *pipes = control<ParamSwitch>(b.editor, PREFIX + flutes::PIPES_ID);
		if (natural == nullptr || pipes == nullptr)
			return missing(__LINE__);
		int bad = !held(natural->isEnabled() && pipes->isEnabled(), __LINE__);
		b.turn(flutes::NATURAL_ID, 1.0f);
		flushChanges();
		bad += !held(!pipes->isEnabled(), __LINE__); // one pipe is not one for each note
		preview(b.editor, "build/claude/cap/blow-harmonic.png");
		return bad;
	}

	// The factory sound itself, as it is loaded, under the messages a keyboard sends.
	int didgeridooAnswersTheWheels()
	{
		Bench b;
		b.processor->prepareToPlay(RATE, BLOCK);
		if (!loadInstrument(*b.processor, "Didgeridoo"))
			return missing(__LINE__);
		flushChanges();
		int bad = !held(b.value(lipwheels::WHEEL_ID) == static_cast<float>(lipwheels::Tongue) && b.value(lipwheels::PITCH_WHEEL_ID) == 1.0f, __LINE__);
		for (const char *lfo : {"", "2_", "3_", "4_", "5_"})
			b.turn(juce::String(lfo) + "lfo_depth", 0.0f);
		b.turn("breathing", EndlessBreath);
		flushChanges();
		for (int i = 0; i < 40; ++i)
		{
			b.hear(2);
			juce::Thread::sleep(20);
		}
		const auto on = juce::MidiMessage::noteOn(1, 38, static_cast<juce::uint8>(90)), forward = juce::MidiMessage::controllerEvent(1, 1, 127), back = juce::MidiMessage::controllerEvent(1, 1, 0);
		b.hear(160, &on);
		const double rest = b.brightness;
		b.hear(160, &forward);
		const double bright = b.brightness;
		b.hear(160, &back);
		std::printf("  didgeridoo: highs %.1f dB, %.1f with the tongue forward, %.1f back\n", rest, bright, b.brightness);
		return bad + !held(bright > rest + 1.5 && std::abs(b.brightness - rest) < 1.5, __LINE__);
	}

	// The ring of the card: it lives while nobody plays, goes down along a phrase, comes back in the pause.
	int airLives()
	{
		Bench b;
		b.pipe(FluteBansuri);
		b.turn(breath::PARAMETER, RunsOut);
		flushChanges();
		showView(*b.processor, b.editor, MainView::Overview, 0);
		b.processor->prepareToPlay(RATE, BLOCK);
		b.hear(200);
		const auto air = [&b] { return b.processor->breath(0); };
		auto *drawing = named<BodyView>(b.editor, "m1_body");
		if (drawing == nullptr)
			return missing(__LINE__);
		const auto seen = [&]
		{
			frames(b.editor);
			return drawing->createComponentSnapshot(drawing->airBounds());
		};
		const auto apart = [](const juce::Image &one, const juce::Image &other)
		{
			int pixels = 0;
			for (int y = 0; y < one.getHeight(); ++y)
				for (int x = 0; x < one.getWidth(); ++x)
					pixels += one.getPixelAt(x, y) != other.getPixelAt(x, y);
			return pixels;
		};
		int bad = !held(air().present() && !air().blowing, __LINE__);
		const auto out = seen();
		b.hear(190); // two seconds later, half a quiet breath
		bad += !held(apart(out, seen()) > 4, __LINE__);
		preview(b.editor, "build/claude/cap/air-rest.png");
		const auto on = juce::MidiMessage::noteOn(1, NOTE, 0.9f), off = juce::MidiMessage::noteOff(1, NOTE);
		b.hear(400, &on);
		const auto low = air();
		frames(b.editor);
		preview(b.editor, "build/claude/cap/air-blown.png");
		bad += !held(low.blowing && low.air < 0.6f, __LINE__);
		b.hear(90, &off); // a second: the lungs are full, and the quiet breath begins
		std::printf("  air: %.2f blown, %.2f after a pause\n", low.air, air().air);
		return bad + !held(air().air > low.air + 0.1f && !air().blowing, __LINE__);
	}

	int lipsHaveTheirPage()
	{
		Bench b;
		b.pipe(FluteFree);
		b.turn("exciter", ExciterLips);
		flushChanges();
		if (!b.page("Lips"))
			return missing(__LINE__);
		auto *wheel = control<ParamMenu>(b.editor, PREFIX + lipwheels::WHEEL_ID), *bend = control<ParamMenu>(b.editor, PREFIX + lipwheels::PITCH_WHEEL_ID);
		if (wheel == nullptr || bend == nullptr)
			return missing(__LINE__);
		int bad = !held(b.value(lipwheels::WHEEL_ID) == static_cast<float>(lipwheels::Tongue) && b.value(lipwheels::PITCH_WHEEL_ID) == 1.0f, __LINE__);
		wheel->choose(lipwheels::Breath);
		flushChanges();
		bad += !held(b.value(lipwheels::WHEEL_ID) == static_cast<float>(lipwheels::Breath), __LINE__);
		preview(b.editor, "build/claude/cap/lips-page.png");
		if (!b.page("Keys"))
			return missing(__LINE__);
		bad += !held(reach<ParamKnob>(b.editor, PREFIX + touch::WEIGHT_ID) != nullptr, __LINE__);
		preview(b.editor, "build/claude/cap/keys-weight.png");
		return bad;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	int bad = 0;
	const std::pair<const char *, int (*)()> scenes[] = {{"a flute is chosen, and every knob of it follows", choosesAFlute}, {"the page and the card show what is heard", showsWhatIsHeard}, {"a reed is chosen, and every knob of it follows", choosesAReed}, {"a flute loses its holes", losesItsHoles}, {"the wheel and the breath controller blow", keyboardBlows}, {"the factory didgeridoo answers the wheels as a player", didgeridooAnswersTheWheels}, {"lips have their page, and the keys their weight", lipsHaveTheirPage}, {"the air of the player lives on the card, played or not", airLives}};
	for (const auto &[name, scene] : scenes)
	{
		const int failed = scene();
		std::printf("  [%s] %s\n", failed == 0 ? "ok" : "FAIL", name);
		bad += failed;
	}
	return bad;
}
