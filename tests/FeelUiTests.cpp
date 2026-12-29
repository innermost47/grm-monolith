// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/GestureTargets.h"
#include "core/GestureConstants.hpp"
#include "core/GestureShapes.h"
#include "core/ParameterRegistry.h"
#include "core/PhraseEdit.h"
#include "core/PhraseEvents.h"
#include "core/ViewMemory.h"
#include "core/ProjectManager.h"
#include "support/EditorHarness.hpp"
#include "support/TestPart.h"
#include "support/VirtualKeyboard.hpp"
#include "style/Theme.hpp"
#include "widgets/PianoLayout.h"
#include "widgets/KeyChoice.h"
#include "widgets/ParamKnob.h"
#include "widgets/FeelPage.h"
#include "widgets/NavRail.h"
#include "widgets/PhraseEditor.h"
#include "widgets/LanePhrase.h"
#include "widgets/QuantizePanel.h"
#include "widgets/SequencerDock.h"
#include <cmath>
#include <cstdio>

// Feel through real gestures: who follows whom, how the ensemble comes along, breathes and rests, and what the view shows of it.
namespace
{
	using namespace grmtest::editor;
	using instrument::Phrase;
	bool passed = true;

	void check(bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	}

	bool near(double a, double b) { return std::abs(a - b) < 1e-6; }

	void liveEnsemble()
	{
		using namespace instrument;
		const auto peak = [](bool enabled)
		{
			auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("live-ensemble"));
			GrmMonolithPluginEditor editor(*processor);
			openAside(editor);
			grmtest::VirtualKeyboard hands(*processor);
			check(loadInstrument(*processor, "Tabla"), "factory Tabla in the processor");
			auto &session = processor->getSequencerData();
			session.clearAll();
			auto &values = processor->getAPVTS();
			values.getParameter(ParameterRegistry::modulePrefix(0) + "keyboard")->setValueNotifyingHost(1.0f);
			values.getParameter(ParameterRegistry::modulePrefix(1) + "keyboard")->setValueNotifyingHost(0.0f);
			auto *route = values.getParameter(ParameterRegistry::modulePrefix(1) + SEQ_ROUTE_ID);
			route->setValueNotifyingHost(0.0f);
			flushChanges();
			hands.settle();
			everybodyFollows(*processor, enabled);
			hands.settle();
			const auto idle = processor->padStrokes(1);
			hands.tap(60, 0.9f, 0.15, 0.5);
			check(processor->padStrokes(1) == idle && !session.feel.present(), "direct MIDI at rest leaves the accompaniment alone");
			session.isPlaying.store(true);
			hands.wait(0.2);
			check(processor->padStrokes(1) == idle, "play cannot collect an earlier gesture");
			hands.tap(60);
			check(processor->padStrokes(1) == idle, "a disconnected sequencer cannot answer a live hand");
			session.isPlaying.store(false);
			route->setValueNotifyingHost(1.0f);
			flushChanges();
			hands.settle();
			frames(editor);
			auto &track = session.tracks[1];
			const auto launch = [&]
			{
				auto *button = named<juce::Button>(editor, "m2_launch");
				return button && clickWindow(*button, button->getLocalBounds().getCentre().toFloat(), 1);
			};
			check(launch() && !track.running.load(), "stop Beta before the solo");
			const auto solo = session.toXml();
			check(launch() && track.running.load(), "restore Beta while stopped");
			session.fromXml(*solo);
			frames(editor);
			check(!track.requested.load() && !track.running.load() && session.feel.enabled() == enabled,
				"reopening the empty track restores its stop independently of Feel");
			session.isPlaying.store(true);
			hands.wait(0.1);
			hands.tap(60);
			check(launch() && track.requested.load() && !track.running.load(), "Beta waits for the bar");
			hands.tap(60);
			check(launch() && !track.requested.load() && launch(), "cancel and renew the launch");
			for (int i = 0; i < 60 && !track.running.load(); ++i)
				hands.wait(0.1);
			check(track.running.load() && processor->padStrokes(1) == idle, "launching cannot replay earlier gestures");
			hands.down(60, 0.9f);
			float strongest = 0.0f;
			for (int i = 0; i < 80; ++i)
			{
				hands.wait(0.01);
				if (i == 9)
					hands.up(60);
				strongest = std::max(strongest, std::max(processor->getModulePeakL(1), processor->getModulePeakR(1)));
			}
			check(session.feel.trace(1, 60).start < 0.0, "no direct MIDI on the answering tabla");
			check((idle != processor->padStrokes(1)) == enabled, "only Feel during playback can answer a live gesture");
			processor->releaseResources();
			return strongest;
		};
		const auto without = peak(false), with = peak(true);
		std::printf("  Processor, second tabla peak, bypass %.6f, listening %.6f\n", without, with);
		check(with > 0.0001f && with > 2.0f * without, "processor MIDI wakes an unarmed second instrument through Feel");
	}

	void feelInput()
	{
		using namespace instrument;
		using Hands = grmtest::VirtualKeyboard;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("feel-input"));
		auto layout = processor->getBusesLayout();
		layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
		check(processor->setBusesLayout(layout) && processor->getTotalNumInputChannels() == 2, "one stereo input is open");
		Hands hands(*processor);
		check(loadInstrument(*processor, "Tabla"), "Tabla for the audio input test");
		auto &data = processor->getSequencerData();
		data.clearAll();
		auto &values = processor->getAPVTS();
		set(values, ParameterRegistry::modulePrefix(place::FIRST_INPUT) + input::SOURCE, input::source(0, true));
		set(values, "m2_keyboard", 0.0f);
		set(values, ParameterRegistry::modulePrefix(1) + SEQ_ROUTE_ID, 1.0f);
		flushChanges();
		hands.settle();
		auto &monitor = processor->inputMonitor();
		monitor.connected("test interface", monitor.revision());
		monitor.choose(true);
		everybodyFollows(*processor, true);
		hands.settle();
		data.metronome.store(true);
		data.isPlaying.store(true);
		const auto idle = processor->padStrokes(1);
		juce::AudioBuffer<float> block(2, Hands::BLOCK);
		juce::MidiBuffer midi;
		const auto process = [&](const float *samples = nullptr)
		{
			block.clear();
			if (samples)
				for (int c = 0; c < block.getNumChannels(); ++c)
					block.copyFrom(c, 0, samples, Hands::BLOCK);
			processor->processBlock(block, midi);
			return data.feel.energy();
		};
		std::vector<float> clickSound(Hands::BLOCK * 32);
		float peak = 0.0f;
		for (int i = 0; i < static_cast<int>(clickSound.size()); i += Hands::BLOCK)
		{
			process();
			std::copy_n(block.getReadPointer(0), Hands::BLOCK, clickSound.data() + i);
			peak = std::max(peak, block.getMagnitude(0, 0, Hands::BLOCK));
		}
		check(peak > 0.0f && data.feel.gesture().start < 0.0 && processor->padStrokes(1) == idle,
			"an audible internal metronome never reaches Feel through a silent open input");
		data.metronome.store(false);
		data.tracks[1].running = data.tracks[1].requested = false;
		float returned = 0.0f;
		for (int i = 0; i < static_cast<int>(clickSound.size()); i += Hands::BLOCK)
			returned = std::max(returned, process(clickSound.data() + i));
		check(returned > 0.0f && data.feel.gesture().start >= 0.0 && processor->padStrokes(1) == idle,
			"a click returned through Audio In reaches the ear but a stopped track stays silent");
		float answer = 0.0f;
		const auto probe = [&](double overtone, float amplitude)
		{
			answer = 0.0f;
			const auto listen = [&](const float *samples)
			{
				const auto level = process(samples);
				answer = std::max({answer, processor->getModulePeakL(1), processor->getModulePeakR(1)});
				return level;
			};
			std::array<float, Hands::BLOCK> input{};
			float maximum = 0.0f;
			for (int b = 0; b < 24; ++b)
			{
				for (int i = 0; i < Hands::BLOCK; ++i)
				{
					const double phase = juce::MathConstants<double>::twoPi * 100.0 * (i + b * Hands::BLOCK) / Hands::RATE;
					input[i] = amplitude * static_cast<float>((std::cos(phase) + overtone * std::cos(9.0 * phase)) / (1.0 + overtone));
				}
				maximum = std::max(maximum, listen(input.data()));
			}
			for (int b = 0; b < 48; ++b)
				listen(nullptr);
			return maximum;
		};
		const auto soft = probe(0.0, 0.05f), medium = probe(0.0, 0.25f), dark = probe(0.0, 0.8f), bright = probe(0.6, 0.8f);
		std::printf("  Feel input: internal click peak %.4f, returned %.4f, soft %.4f, medium %.4f, bass %.4f, bright %.4f\n",
			peak, returned, soft, medium, dark, bright);
		check(soft > 0.0f && soft < 0.06f && medium > soft && medium < 0.3f && dark > medium && bright > medium && std::max(dark, bright) < 1.0f &&
			data.feel.energy() == 0.0f && processor->padStrokes(1) == idle,
			"input effort follows level and settles without starting a stopped percussion part");
		data.tracks[1].running = data.tracks[1].requested = true;
		probe(0.0, 0.05f);
		const float light = answer;
		const auto stroke = processor->padStrokes(1);
		probe(0.0, 0.8f);
		std::printf("  Tabla reply peak for 5 and 80 percent input: %.8f, %.8f\n", light, answer);
		check(stroke != idle && processor->padStrokes(1) != stroke && light > 0.0f && answer > 2.0f * light,
			"an actual light tabla reply stays quieter than a firm one on the relaunched track");
		auto &step = data.steps(1)[2];
		step.note.store(FIRST_PAD_KEY);
		step.gate.store(true);
		const auto written = [&](float amplitude)
		{
			data.isPlaying.store(false);
			for (int b = 0; b < 240; ++b)
				process();
			auto expected = processor->padStrokes(1);
			data.isPlaying.store(true);
			probe(0.0, amplitude);
			++expected[0];
			check(processor->padStrokes(1) == expected, "the incoming hand leaves the single written tabla stroke in place");
			return answer;
		};
		const auto gentle = written(0.05f), strong = written(0.8f);
		std::printf("  Written tabla peak for 5 and 80 percent input: %.8f, %.8f\n", gentle, strong);
		check(gentle > 0.0f && strong > 2.0f * gentle, "the same written pad follows the audio input dynamics");
		step.gate.store(false);
		data.tracks[1].running = data.tracks[1].requested = false;
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		frames(editor);
		auto *rail = findVisible<NavRail>(editor, [](const auto &) { return true; });
		const auto click = [&](juce::Component *target, int count = 1)
		{
			const bool hit = target && clickWindow(*target, target->getLocalBounds().getCentre().toFloat(), count);
			frames(editor);
			return hit;
		};
		const auto view = [&](const char *name) { return rail && click(named<juce::Button>(*rail, name)); };
		const auto page = [&] { return named<FeelPage>(editor, "Feel"); };
		check(view("Feel") && page(), "the hand on the rail opens Feel");
		const auto prefix = ParameterRegistry::modulePrefix(place::FIRST_INPUT);
		const auto id = prefix + feel::SENSITIVITY;
		const auto read = [&] { return values.getRawParameterValue(id)->load(); };
		const auto dial = [&](const char *key) { return named<juce::Slider>(editor, juce::String(prefix + key)); };
		const auto drag = [&](const char *key, float by)
		{
			auto *knob = dial(key);
			const bool moved = knob && dragWindow(*knob, knob->getLocalBounds().getCentre().toFloat(), {0.0f, by});
			frames(editor);
			hands.settle(50);
			return moved;
		};
		const auto choose = [&](int strip)
		{
			return page() && click(named<juce::TextButton>(*page(), input::NAMES[strip])) &&
				processor->viewState().feelInput.load() == strip;
		};
		check(drag(feel::SENSITIVITY, 42.0f) && read() < -3.0f && probe(0.0, 0.25f) < medium * 0.75f,
			"turning down the listening sensitivity softens the same input");
		const float reduced = read();
		processor->edits().move(false);
		frames(editor);
		const bool undone = std::abs(read()) < 0.001f;
		processor->edits().move(true);
		frames(editor);
		check(undone && near(read(), reduced), "undo and redo the listening gesture");
		check(choose(1) && choose(2) && choose(3) && view("Mixer") && view("Mixer") && view("Gestures") && view("Feel") &&
			named<juce::Slider>(editor, juce::String(ParameterRegistry::modulePrefix(place::FIRST_INPUT + 3) + feel::SENSITIVITY)) &&
			near(values.getRawParameterValue(ParameterRegistry::modulePrefix(place::FIRST_INPUT + 3) + feel::SENSITIVITY)->load(), 0.0),
			"each strip has its own sound check, returning to the last strip");
		juce::MemoryBlock saved;
		processor->getStateInformation(saved);
		check(choose(0) && click(dial(feel::SENSITIVITY), 2) && std::abs(read()) < 0.001f, "a double click restores input sensitivity");
		check(drag(feel::THRESHOLD, -160.0f) && probe(0.0, 0.05f) == 0.0f && probe(0.0, 0.8f) > 0.0f,
			"the threshold ignores a light touch while a strong gesture still gets through");
		check(click(dial(feel::THRESHOLD), 2) && drag(feel::CURVE, -65.0f) && probe(0.0, 0.25f) < medium * 0.9f,
			"the response curve gives more room to strong gestures");
		const auto weight = [&] { return values.getRawParameterValue(prefix + feel::TONE)->load(); };
		check(near(weight(), feel::TONE_SHARE) && drag(feel::TONE, 60.0f) && weight() < feel::TONE_SHARE - 0.1f, "a dial says how much the colour of the sound counts");
		check(click(dial(feel::TONE), 2) && near(weight(), feel::TONE_SHARE), "a double click gives the colour its share back");
		processor->inputNames().set(place::FIRST_INPUT + 1, "Guitar");
		frames(editor);
		const auto *tab = named<juce::TextButton>(*page(), input::NAMES[1]);
		check(tab && tab->getButtonText() == "Guitar", "an input wears in Feel the name it has in the mixer");
		processor->inputNames().set(place::FIRST_INPUT + 1, {});
		frames(editor);
		check(tab && tab->getButtonText() == input::NAMES[1], "without a name it is Audio In again");
		processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		frames(editor);
		check(near(read(), reduced) && processor->viewState().shown() == MainView::Feel && processor->viewState().feelInput.load() == 3,
			"the project remembers calibration and the selected audio input");
		auto legacy = processor->sessionXml();
		auto *params = legacy->getChildByName(values.state.getType().toString());
		if (params)
			for (int strip = 0; strip < input::COUNT; ++strip)
				for (const auto *key : {feel::SENSITIVITY, feel::THRESHOLD, feel::CURVE, feel::TONE})
					if (auto *param = params->getChildByAttribute(APVTS_PARAM_ID, ParameterRegistry::modulePrefix(place::FIRST_INPUT + strip) + key))
						params->removeChildElement(param, true);
		check(params && processor->restore(*legacy) && std::abs(read()) < 0.001f, "an older project cannot inherit another project's input sensitivity");
		editor.setSize(780, 480);
		frames(editor);
		check(choose(0) && dial(feel::CURVE) && dial(feel::CURVE)->isShowing(), "all input settings remain reachable in a small window");
		processor->releaseResources();
	}

	// The switch of each module: seen and clicked in Overview, in Focus and in Feel, played, saved, undone, and found again in an old project.
	void feelModules()
	{
		using namespace instrument;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("feel-modules"));
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		grmtest::VirtualKeyboard hands(*processor);
		check(loadInstrument(*processor, "Tabla"), "Tabla on Alpha");
		auto &data = processor->getSequencerData();
		data.clearAll();
		auto &values = processor->getAPVTS();
		set(values, "m2_geom", static_cast<float>(GEOM_PLATE));
		set(values, "m1_keyboard", 0.0f);
		set(values, "m2_keyboard", 1.0f);
		set(values, "m1_sequencer", 1.0f);
		set(values, "m2_sequencer", 1.0f);
		flushChanges();
		hands.settle();
		showView(*processor, editor, MainView::Overview);
		const auto follows = [&](int m) { return values.getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(m)) + feel::ON)->load() >= 0.5f; };
		const auto icon = [&](int m) { return named<IconButton>(editor, juce::String(ParameterRegistry::modulePrefix(m)) + feel::ON); };
		const auto click = [&](juce::Component *one)
		{
			const bool hit = one && one->isShowing() && clickWindow(*one, one->getLocalBounds().getCentre().toFloat(), 1);
			frames(editor);
			hands.settle();
			return hit;
		};
		check(named<juce::TextButton>(editor, "Feel") == nullptr || findVisible<NavRail>(editor, [&](auto &rail) { return named<juce::Button>(rail, "Feel") != nullptr; }) != nullptr,
			"the transport has no Feel any more, the rail still opens the view");
		check(!follows(0) && !follows(1) && click(icon(0)) && follows(0) && !follows(1) && data.feel.hears(0) && !data.feel.hears(1), "one click in Overview: Alpha follows, alone");
		check(icon(0) && icon(0)->getToggleState() && !icon(1)->getToggleState(), "and its icon stays lit");
		processor->edits().move(false);
		frames(editor);
		check(!follows(0), "one undo takes it back");
		processor->edits().move(true);
		frames(editor);
		hands.settle();
		check(follows(0), "and one redo gives it again");

		// A written tabla on both, Alpha follows, a hand on Beta.
		for (int t : {0, 1})
			for (int i : {0, 4, 8, 12})
			{
				auto &step = data.steps(t)[i];
				step.note.store(t == 0 ? FIRST_PAD_KEY : 60);
				step.velocity.store(0.6f);
				step.gate.store(true);
			}
		data.tracks[0].running = data.tracks[0].requested = data.tracks[1].running = data.tracks[1].requested = true;
		data.isPlaying.store(true);
		hands.wait(0.1);
		check(!data.feel.present(0) && !data.feel.present(1), "two written parts alone: each plays its own");
		hands.tap(60, 0.9f, 0.05, 0.02);
		check(data.feel.present(0) && !data.feel.present(1), "a hand on Beta leads Alpha, not Beta");
		hands.wait(2.5);
		set(values, "m1_keyboard", 1.0f);
		set(values, "m2_keyboard", 0.0f);
		flushChanges();
		hands.settle();
		hands.tap(FIRST_PAD_KEY, 0.9f, 0.05, 0.02);
		check(!data.feel.present(0), "a hand on Alpha leaves the part of Alpha alone");
		check(data.feel.dials[0].playedForce.load() < 0.0f, "and draws no mark on its own knobs");
		check(click(icon(0)) && !follows(0) && !data.feel.enabled() && click(icon(0)) && data.feel.hears(0), "off then on in the middle of the song");
		data.isPlaying.store(false);
		hands.wait(0.1);

		// Focus and Feel show the same switch.
		processor->viewState().focusOf(0).topic.store(static_cast<int>(FocusTopic::Keys));
		showView(*processor, editor, MainView::Focus, 0);
		const auto leverOf = [&](const char *id) -> juce::Button *
		{
			auto *one = control<ParamSwitch>(editor, juce::String("m1_") + id);
			return one ? &one->getButton() : nullptr;
		};
		auto *lever = leverOf(feel::ON);
		auto *blank = leverOf(feel::BLANK);
		check(lever && blank && lever->getToggleState() && blank->isEnabled() && !blank->getToggleState(), "Focus says it too, and that blank pages stay silent");
		check(click(lever) && !follows(0) && !blank->isEnabled(), "off in Focus, nothing is left to choose for blank pages");
		showView(*processor, editor, MainView::Feel);
		auto *line = leverOf(feel::ON);
		check(click(line) && follows(0), "and it comes back from the Feel view");
		set(values, "m3_geom", static_cast<float>(GEOM_STRING));
		set(values, "m3_keytrack", 1.0f);
		set(values, "m3_string_set", static_cast<float>(Tanpura));
		flushChanges();
		frames(editor);
		auto *tanpura = control<ParamSwitch>(editor, juce::String("m3_") + feel::ON);
		check(tanpura && !tanpura->isEnabled() && line->isEnabled(), "a tanpura keeps its own turn: its switch is out of reach");

		// A project, new then old.
		juce::MemoryBlock saved;
		processor->getStateInformation(saved);
		set(values, "m1_feel", 0.0f);
		set(values, "m2_feel", 1.0f);
		processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		check(follows(0) && !follows(1), "a project remembers who follows");
		const auto old = [&](bool on)
		{
			auto session = processor->sessionXml();
			session->getChildByName("SEQUENCER")->setAttribute("feel", on);
			const std::function<void(juce::XmlElement &)> forget = [&](juce::XmlElement &xml)
			{
				for (int i = xml.getNumChildElements(); --i >= 0;)
					if (auto *child = xml.getChildElement(i); child->getStringAttribute(APVTS_PARAM_ID).endsWith("_feel") || child->getStringAttribute(APVTS_PARAM_ID).endsWith("_feel_blank"))
						xml.removeChildElement(child, true);
					else
						forget(*child);
			};
			forget(*session);
			return processor->restore(*session);
		};
		check(old(true) && follows(0) && follows(1) && follows(2) && follows(3) && values.getRawParameterValue("m1_feel_blank")->load() < 0.5f,
			"a project saved with the one button on: every module follows, blank pages stay silent");
		check(old(false) && !follows(0) && !follows(3), "saved with it off: nobody does");
		processor->releaseResources();
	}

	// The musician plays, breathes, stops, and comes back, in the application as it opens.
	void feelEnergy()
	{
		using namespace instrument;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("feel-energy"));
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		grmtest::VirtualKeyboard hands(*processor);
		check(loadInstrument(*processor, "Sitar and Tabla"), "a sitar, a tanpura and two drums");
		auto &data = processor->getSequencerData();
		data.clearAll();
		auto &values = processor->getAPVTS();
		constexpr int SITAR = 0, TABLA = 2, NA = 40; // of the small drum: the keys below are those of the deep one
		for (int m = 0; m < NUM_MODULES; ++m)
			set(values, ParameterRegistry::modulePrefix(m) + "keyboard", m == SITAR ? 1.0f : 0.0f);
		set(values, "m3_sequencer", 1.0f);
		set(values, "m3_feel", 1.0f);
		for (int i = 0; i < 16; i += 2)
		{
			auto &step = data.steps(TABLA)[i];
			step.note.store(NA);
			step.velocity.store(i % 8 == 0 ? 0.8f : 0.6f);
			step.gate.store(true);
		}
		data.tracks[TABLA].running = data.tracks[TABLA].requested = true;
		data.setKey(0, 0);
		flushChanges();
		hands.settle();
		processor->viewState().module.store(TABLA);
		showView(*processor, editor, MainView::Feel);
		check(press(editor, "Play"), "the drums start alone");
		const auto loud = [&](double seconds)
		{
			float peak = 0.0f;
			for (int i = 0; i < static_cast<int>(seconds * 100.0); ++i)
			{
				hands.wait(0.01);
				peak = std::max({peak, processor->getModulePeakL(TABLA), processor->getModulePeakR(TABLA)});
			}
			return juce::Decibels::gainToDecibels(peak);
		};
		const auto phrase = [&](double seconds, float force)
		{
			for (int i = 0; i < static_cast<int>(seconds * 4.0); ++i)
				hands.tap(60 + i % 5, force, 0.15, 0.1);
		};
		const auto &feel = data.feel;
		loud(12.0);
		const double laid = feel.lift(TABLA), beside = loud(2.0);
		set(values, "feel_rest", 0.0f);
		hands.settle();
		loud(40.0);
		const double written = loud(2.0);
		std::printf("  Tabla alone: beside the drone %+.1f dB (lift %.2f), as written %+.1f dB (lift %.2f)\n", beside, laid, written, feel.lift(TABLA));
		check(std::abs(feel.lift(TABLA)) < 0.05 && laid <= 0.0 && beside > -50.0, "alone, the drums settle beside the drone, or on their score");
		phrase(8.0, 0.3f);
		const double soft = loud(2.0);
		phrase(16.0, 0.95f);
		const double firm = loud(2.0), top = feel.lift(TABLA);
		loud(3.0);
		const double kept = feel.lift(TABLA);
		loud(40.0);
		const double after = loud(2.0);
		std::printf("  Under a soft sitar %+.1f dB, a firm one %+.1f dB (lift %.2f), five seconds after it stopped %.2f, forty later %+.1f dB\n", soft, firm, top, kept, after);
		check(soft < written - 2.0 && soft > written - 24.0 && firm > written + 1.0, "they go along with the sitar, both ways, and are never lost");
		check(kept > 0.75 * top && std::abs(after - written) < 1.0, "they keep the momentum, then come back to the score");
		check(feel.lift(SITAR) == 0.0 && feel.dials[SITAR].playedForce.load() < 0.0f, "the sitar is not carried by itself");

		// The view: it shows who is followed, and stays still when asked to.
		auto *scope = findVisible<FeelScope>(editor, [](const auto &) { return true; });
		processor->viewState().module.store(TABLA);
		frames(editor);
		std::printf("  Scope: %d, end %d\n", scope ? scope->accompanist() : -2, scope ? static_cast<int>(scope->shownEnd()) : -2);
		check(scope && scope->accompanist() == TABLA && scope->shownEnd() > 0 && feel.past().read(scope->shownEnd() - 1).energy[TABLA] > 0.0f, "the energy of the drums is drawn");
		auto *follow = scope ? named<juce::TextButton>(*scope, "Follow Feel") : nullptr;
		const auto click = [&](juce::Component *one)
		{
			const bool hit = one && one->isShowing() && clickWindow(*one, one->getLocalBounds().getCentre().toFloat(), 1);
			frames(editor);
			return hit;
		};
		check(click(follow) && !processor->viewState().feelFollows.load(), "one click keeps the curves still");
		const auto still = scope->shownEnd();
		hands.wait(1.0);
		frames(editor);
		check(scope->shownEnd() == still && feel.past().end() > still, "while the ensemble goes on");
		juce::MemoryBlock saved;
		processor->getStateInformation(saved);
		check(click(follow) && scope->shownEnd() > still, "and one more joins the music again");
		processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		check(!processor->viewState().feelFollows.load() && values.getRawParameterValue("feel_rest")->load() == 0.0f, "the project remembers that, and how the ensemble rests");
		check(press(editor, "Play"), "stop");
		hands.wait(0.2);
		check(feel.lift(TABLA) == 0.0 && feel.dials[TABLA].playedForce.load() < 0.0f, "stopped, no mark is left on the knobs");
		processor->releaseResources();
	}

	// What may happen in full play: a cable pulled out, another scene, another page. Nothing leaps, nobody is lost.
	void feelTurns()
	{
		using namespace instrument;
		using Hands = grmtest::VirtualKeyboard;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("feel-turns"));
		auto layout = processor->getBusesLayout();
		layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
		check(processor->setBusesLayout(layout), "one stereo input is open");
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		Hands hands(*processor);
		check(loadInstrument(*processor, "Tabla"), "a tabla behind a guitar");
		auto &data = processor->getSequencerData();
		data.clearAll();
		auto &values = processor->getAPVTS();
		const auto source = ParameterRegistry::modulePrefix(place::FIRST_INPUT) + input::SOURCE;
		set(values, source, input::source(0, true));
		set(values, "m2_keyboard", 0.0f);
		set(values, "m2_sequencer", 1.0f);
		constexpr int TABLA = 1;
		for (int scene : {0, 1})
			for (int i = 0; i < 16; i += 2)
			{
				auto &step = data.steps({scene, TABLA})[i];
				step.note.store(FIRST_PAD_KEY + scene);
				step.velocity.store(0.6f);
				step.gate.store(true);
			}
		data.tracks[TABLA].running = data.tracks[TABLA].requested = true;
		flushChanges();
		hands.settle();
		auto &monitor = processor->inputMonitor();
		monitor.connected("test interface", monitor.revision());
		monitor.choose(true);
		everybodyFollows(*processor, true);
		hands.settle();
		data.isPlaying.store(true);
		const auto &feel = data.feel;
		juce::AudioBuffer<float> block(2, Hands::BLOCK);
		juce::MidiBuffer midi;
		int at = 0;
		double leap = 0.0, before = 0.0;
		bool finite = true;
		// A guitar, four strokes a second, its cable always plugged on this side.
		const auto play = [&](double seconds, float force)
		{
			leap = 0.0;
			for (int b = 0; b < static_cast<int>(seconds * Hands::RATE / Hands::BLOCK); ++b)
			{
				for (int i = 0; i < Hands::BLOCK; ++i, ++at)
				{
					const double since = (at % 12000) / Hands::RATE;
					const auto x = static_cast<float>(force * std::exp(-7.0 * since) * std::sin(juce::MathConstants<double>::twoPi * 196.0 * since));
					block.setSample(0, i, x);
					block.setSample(1, i, x);
				}
				processor->processBlock(block, midi);
				finite &= std::isfinite(block.getMagnitude(0, 0, Hands::BLOCK));
				leap = std::max(leap, std::abs(feel.lift(TABLA) - before));
				before = feel.lift(TABLA);
			}
			return before;
		};
		play(5.0, 0.15f);
		const double led = play(8.0, 0.8f);
		check(led > 0.3, "the guitar takes the tabla along");
		showView(*processor, editor, MainView::Room);
		showView(*processor, editor, MainView::Overview);
		showView(*processor, editor, MainView::Feel);
		const double turned = play(1.0, 0.8f), pages = leap;
		const auto first = processor->padStrokes(TABLA);
		data.editedScene.store(1);
		const double other = play(3.0, 0.8f), scenes = leap;
		check(turned > 0.8 * led && other > 0.8 * led && std::max(pages, scenes) < 0.1, "other pages, another scene: the momentum goes on, without a leap");
		check(processor->padStrokes(TABLA)[1] > first[1], "and the tabla plays the part of that scene");
		set(values, source, 0.0f);
		const double cut = play(2.0, 0.8f), pulled = leap;
		const double gone = play(40.0, 0.8f);
		std::printf("  Led %.2f, other pages %.2f, other scene %.2f (leaps %.3f, %.3f), pulled out %.2f (leap %.3f), at rest %.2f\n", led, turned, other, pages, scenes, cut, pulled, gone);
		check(cut > 0.6 * other && pulled < 0.1 && std::abs(gone) < 0.05, "the cable pulled out is a guitar that stops: the momentum, then rest");
		set(values, source, input::source(0, true));
		play(0.5, 0.0f);
		check(play(6.0, 0.8f) > 0.2 && finite, "plugged again, it leads again");
		set(values, "feel_depth", 0.0f);
		play(0.5, 0.8f);
		check(play(0.5, 0.8f) == 0.0, "without depth, the score as it is written");
		processor->releaseResources();
	}

	void feelDials()
	{
		using namespace instrument;
		using Theme = grm::CustomLookAndFeel;
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("feel-dials"));
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		grmtest::VirtualKeyboard hands(*processor);
		check(loadInstrument(*processor, "Didgeridoo"), "a drone for the live dials");
		auto &data = processor->getSequencerData();
		data.clearAll();
		auto &values = processor->getAPVTS();
		set(values, "m1_force", 16.0f);
		set(values, "m1_hardness", 0.9f);
		// The hand plays Beta: what it does on Alpha would leave the drone of Alpha as it is.
		set(values, "m1_keyboard", 0.0f);
		set(values, "m2_geom", static_cast<float>(GEOM_PLATE));
		set(values, "m2_keyboard", 1.0f);
		set(values, ParameterRegistry::modulePrefix(0) + SEQ_ROUTE_ID, 1.0f);
		Phrase drone;
		drone.drone = drone.enabled = drone.chords = true;
		drone.loopEnd = drone.length = 4.0;
		drone.notes = {{0.0, 4.0, 48, 0.65f}};
		data.phrases.set({0, 0}, drone);
		data.tracks[0].running.store(true);
		flushChanges();
		hands.settle();
		everybodyFollows(*processor, true);
		hands.settle();
		showView(*processor, editor, MainView::Overview);
		const auto marker = [&](const char *id, Theme::Mover source = Theme::Mover::Feel)
		{
			auto *knob = named<juce::Slider>(editor, id);
			return knob ? Theme::modulation(*knob, source).value_or(-1.0f) : -2.0f;
		};
		const auto wait = [&] { hands.wait(0.35); frames(editor); };
		const auto &dial = data.feel.dials[0];
		auto *anchor = values.getParameter("m1_force");
		const float high = anchor->getValue();
		hands.tap(60, 0.8f, 0.1, 0.1);
		frames(editor);
		check(marker("m1_force") == -1.0f && marker("m1_hardness") == -1.0f, "a stopped hand draws no Feel markers");
		check(press(editor, "Play"), "play the held drone");
		wait();
		check(marker("m1_force") == -1.0f, "a score alone leaves the anchor alone");
		hands.down(60, 0.96f);
		wait();
		const auto firm = marker("m1_force");
		hands.up(60);
		for (int i = 0; i < 8; ++i) // the ensemble follows a phrase, not one light note
			hands.tap(62, 0.08f, 0.15, 0.1);
		hands.down(62, 0.08f);
		wait();
		const auto soft = marker("m1_force"), contact = marker("m1_hardness");
		std::printf("  Force travel: firm %.4f, anchor %.4f, soft %.4f, contact %.4f\n", firm, high, soft, contact);
		check(firm > high && soft >= 0.0f && soft < high && contact >= 0.0f && contact < 0.9f &&
			near(soft, anchor->convertTo0to1(dial.playedForce.load())) && near(contact, dial.playedHardness.load()) &&
			anchor->getValue() == high, "the live values move on both sides without writing the knobs");
		set(values, "m1_force", 5.0f);
		flushChanges();
		wait();
		check(dial.playedForce.load() > 0.0f && dial.playedForce.load() < 5.0f, "moving the anchor redirects the sounding breath");
		hands.up(62);
		hands.down(64, 0.96f);
		wait();
		check(dial.playedForce.load() > 5.0f, "a new accent returns above the new anchor without a reset");
		drone.curve(LfoForce) = {{0.0, 0.66f}, {4.0, 0.66f}};
		data.phrases.set({0, 0}, drone);
		set(values, juce::String(ParameterRegistry::lfoPrefix("m1_", 0)) + gestures::TARGET_ID, static_cast<float>(LfoForce));
		set(values, "m1_lfo_depth", 0.2f);
		flushChanges();
		wait();
		check(marker("m1_force") >= 0.0f && marker("m1_force", Theme::Mover::Gesture) != -1.0f &&
			near(marker("m1_force", Theme::Mover::Sequence), 0.66), "score, LFO and live hand coexist on one knob");
		drone.locked.set(LfoForce);
		data.phrases.set({0, 0}, drone);
		wait();
		check(marker("m1_force") == -1.0f && marker("m1_hardness") >= 0.0f, "locking the force curve leaves contact free");
		hands.pedal(true);
		hands.up(64);
		wait();
		check(marker("m1_hardness") >= 0.0f, "the pedal keeps the live contact visible");
		data.isPlaying.store(false);
		wait();
		check(marker("m1_hardness") == -1.0f, "stopping clears the live marker even with the pedal down");
		hands.pedal(false);
		data.isPlaying.store(true);
		wait();
		check(marker("m1_hardness") == -1.0f, "playback does not restore an expired gesture");
		hands.down(60, 0.12f);
		wait();
		check(marker("m1_hardness") >= 0.0f, "a new hand wakes the unlocked control again");
		everybodyFollows(*processor, false);
		hands.settle();
		wait();
		check(marker("m1_hardness") == -1.0f && near(values.getRawParameterValue("m1_force")->load(), 5.0),
			"bypass removes the live marker and keeps the new anchor");
		hands.up(60);
		wait();
		processor->releaseResources();
	}

	void writtenDaf()
	{
		using namespace instrument;
		const auto peak = [](float velocity, float returnVelocity)
		{
			auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("written-daf"));
			GrmMonolithPluginEditor editor(*processor);
			openAside(editor);
			grmtest::VirtualKeyboard hands(*processor);
			check(loadInstrument(*processor, "Daf"), "factory Daf in the processor");
			auto &session = processor->getSequencerData();
			session.clearAll();
			auto &values = processor->getAPVTS();
			const auto first = ParameterRegistry::modulePrefix(0), second = ParameterRegistry::modulePrefix(1);
			const auto defaults = ParameterRegistry::defaults();
			for (const auto &[id, value] : defaults.values)
				if (id.rfind(first, 0) == 0)
				{
					auto *source = values.getParameter(id);
					if (auto *target = values.getParameter(second + id.substr(first.size())))
						target->setValueNotifyingHost(source->getValue());
					source->setValueNotifyingHost(source->convertTo0to1(value));
				}
			values.getParameter(first + "keyboard")->setValueNotifyingHost(1.0f);
			auto *link = values.getParameter(ParameterRegistry::couplingId(0, 1));
			link->setValueNotifyingHost(link->convertTo0to1(0.0f));
			values.getParameter(second + "keyboard")->setValueNotifyingHost(0.0f);
			values.getParameter(second + SEQ_ROUTE_ID)->setValueNotifyingHost(1.0f);
			for (int i : {0, 2, 5, 8, 10, 12, 13})
			{
				auto &step = session.steps(1)[i];
				step.note.store(FIRST_PAD_KEY + i % 4);
				step.gate.store(true);
			}
			session.tracks[1].running.store(true);
			flushChanges();
			hands.settle();
			everybodyFollows(*processor, true);
			hands.settle();
			check(press(editor, "Play"), "start the written pattern");
			const auto listen = [&](int windows)
			{
				float result = 0.0f;
				for (int i = 0; i < windows; ++i)
				{
					hands.wait(0.01);
					result = std::max({result, processor->getModulePeakL(1), processor->getModulePeakR(1)});
				}
				return result;
			};
			check(listen(31) > 0.0001f && session.isPlaying.load() && !session.feel.present(), "written Daf plays immediately without a performer");
			auto expected = processor->padStrokes(1);
			check(expected[0] == 1 && expected[2] == 1, "both written pickups sound exactly once");
			hands.down(60, velocity);
			const auto gap = listen(20);
			check(expected == processor->padStrokes(1), "no free pad in the gap before the next written attack");
			const auto result = listen(25);
			std::printf("  Daf peak between steps %.9f, at the strike %.9f\n", gap, result);
			++expected[1];
			check(expected == processor->padStrokes(1), "only the pad written at the sixth step sounds");
			hands.pedal(true);
			hands.up(60);
			hands.wait(1.1);
			check(session.feel.present(), "the pedal holds the listening window");
			hands.pedal(false);
			hands.wait(1.2);
			check(!session.feel.present(), "the written part cannot sustain itself");
			const auto still = processor->padStrokes(1);
			// Return two full bars after the first touch, with the opposite dynamics.
			listen(125);
			check(still != processor->padStrokes(1), "the written pattern continues after the hand leaves");
			for (int i = 0; i < 8; ++i) // one bar
				hands.tap(60, returnVelocity, 0.1, 0.15);
			auto again = processor->padStrokes(1);
			hands.down(60, returnVelocity);
			const auto replay = listen(45);
			hands.up(60);
			++again[1];
			check(again == processor->padStrokes(1), "the same pad returns on the same step after silence");
			std::printf("  Written Daf on return %.9f\n", replay);
			check(returnVelocity > velocity ? replay > 2.0f * result : result > 2.0f * replay && replay > 0.00001f,
				"the Daf follows a change of touch in the same take");
			values.getParameter(second + "keyboard")->setValueNotifyingHost(1.0f);
			flushChanges();
			listen(75);
			check(again != processor->padStrokes(1), "routing Beta to the keyboard preserves the written part");
			again = processor->padStrokes(1);
			everybodyFollows(*processor, false);
			hands.settle();
			check(listen(75) > 0.0001f && again != processor->padStrokes(1), "bypass restores the part without another key");
			processor->releaseResources();
			return result;
		};
		const auto soft = peak(0.16f, 0.96f), firm = peak(0.96f, 0.16f);
		std::printf("  Processor, written Daf peak, soft %.6f, firm %.6f\n", soft, firm);
		check(soft > 0.00001f && firm > 2.0f * soft, "same Daf pattern follows the strength of the hand");
	}
}

// Each scene has its own plugin: as many programs as scenes may share them out.
int main(int argc, char **argv)
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	grmtest::TestPart part;
	if (argc > 2 && juce::String(argv[1]) == "--part" && !part.read(argv[2]))
		return 1;
	void (*const scenes[])() = {feelEnergy, feelTurns, feelInput, feelModules, feelDials, writtenDaf, liveEnsemble};
	for (int i = 0; i < static_cast<int>(std::size(scenes)); ++i)
		if (part.holds(i))
			scenes[i]();
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
