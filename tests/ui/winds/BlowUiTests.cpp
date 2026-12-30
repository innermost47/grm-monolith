// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/window/ViewState.hpp"
#include "support/stage/EditorHarness.hpp"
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

		Bench() { openAside(editor); }
		~Bench() { folder.deleteRecursively(); }
		void turn(const juce::String &suffix, float value) { set(processor->getAPVTS(), PREFIX + suffix, value); }
		float value(const juce::String &suffix) { return processor->getAPVTS().getRawParameterValue(PREFIX + suffix)->load(); }
		// The page of the flute, wherever the window was.
		bool page()
		{
			flushChanges();
			showView(*processor, editor, MainView::Focus, 0);
			return turnTo(editor, "Blow");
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
			double sum = 0.0;
			for (int i = 0; i < blocks; ++i)
			{
				juce::MidiBuffer midi;
				if (i == 0 && first != nullptr)
					midi.addEvent(*first, 0);
				audio.clear();
				processor->processBlock(audio, midi);
				if (i >= blocks / 2)
					sum += std::pow(audio.getRMSLevel(0, 0, BLOCK), 2.0);
				if (i % 8 == 0)
					juce::Thread::sleep(1); // the solver answers on its own thread
			}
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
		bad += !held(wheel->isEnabled() && b.value(flutes::WHEEL_ID) == 1.0f, __LINE__);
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
		return !held(usual > -70.0 && hard > usual + 3.0 && std::abs(rested - usual) < 2.0, __LINE__) + !held(silent < usual - 20.0 && std::abs(again - usual) < 2.0, __LINE__);
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	int bad = 0;
	const std::pair<const char *, int (*)()> scenes[] = {{"a flute is chosen, and every knob of it follows", choosesAFlute}, {"the page and the card show what is heard", showsWhatIsHeard}, {"the wheel and the breath controller blow", keyboardBlows}};
	for (const auto &[name, scene] : scenes)
	{
		const int failed = scene();
		std::printf("  [%s] %s\n", failed == 0 ? "ok" : "FAIL", name);
		bad += failed;
	}
	return bad;
}
