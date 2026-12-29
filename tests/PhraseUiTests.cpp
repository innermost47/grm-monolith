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

// The phrase editor through real gestures: the piano roll, the curves of the knobs, the steps and the phrase, a recording.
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

	std::function<void()> shapeAction(const juce::PopupMenu &menu, const juce::String &name)
	{
		for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
			if (item.getItem().text == name && item.getItem().isEnabled)
				return item.getItem().action;
		return {};
	}

	bool loadInstrument(GrmMonolithAudioProcessor &processor, const juce::String &name)
	{
		auto &presets = processor.getPresetManager();
		for (int i = 0; i < presets.programCount(); ++i)
			if (instrument::PresetManager::titleOf(presets.programName(i)) == name)
			{
				processor.edits().choosePreset(i);
				return true;
			}
		return false;
	}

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

	void paintStrokes(bool paint)
	{
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("strokes"));
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		auto &data = processor->getSequencerData();
		data.clearAll();
		if (!enterRoll(editor, 0, paint ? "Paint roll" : "Drone roll"))
			return check(false, "open a brush roll");
		auto *roll = named<PhraseRoll>(editor, "Phrase notes");
		if (!roll)
			return check(false, "the keyboard and roll are in sight");
		const auto read = [&] { return data.phrases.edit(data.shown(0)); };
		const auto at = [&](double t, int key) { return juce::Point<float>(roll->x(t), roll->getFrame().row(key).getCentreY()); };
		const int key = static_cast<int>(roll->getFrame().low) + 3;
		const double width = roll->getFrame().end - roll->getFrame().start;
		const auto height = roll->getFrame().rowHeight();
		check(press(*roll, "Zoom pitch in") && roll->getFrame().rowHeight() > height && near(roll->getFrame().end - roll->getFrame().start, width), "Y zoom only enlarges key rows");
		press(*roll, "Zoom pitch out");
		dragMouse(*roll, at(1.5, key), at(2.5, key));
		const auto held = read();
		dragMouse(*roll, at(1.0, key), at(3.0, key));
		const auto clipped = read();
		check(held.notes.size() == 1 && clipped.notes.size() == 3 && clipped.notes[1] == held.notes.front(),
			"drawing through a held note leaves two separate tails");
		check(processor->edits().move(false) && read().notes == held.notes && processor->edits().move(true) &&
			read().notes == clipped.notes && processor->edits().move(false) && processor->edits().move(false) && read().notes.empty(),
			"undo and redo of an overdraw leave no hidden attacks");
		frames(editor);
		dragMouse(*roll, at(1.0, key), at(3.0, key + 6));
		const auto one = read();
		if (one.notes.size() != 1 || one.notes.front().contour.empty())
			return check(false, "one drag builds a note with its own bend");
		if (paint)
		{
			check(one.paint && one.notes.front().brush == instrument::PhraseNote::Brush::Legato, "Paint starts joined");
			const auto &stroke = one.notes.front();
			dragMouse(*roll, at(stroke.start, stroke.note), at(stroke.start, stroke.note + 5));
			const auto changed = read();
			const auto &first = changed.notes.front();
			check(first.start == stroke.start && first.note != stroke.note && first.note + first.contour.back().value == stroke.note + stroke.contour.back().value,
				  "the start dot changes the attack and leaves the rest in place");
			check(processor->edits().move(false) && read().notes == one.notes, "undo restores the complete painted line");
			frames(editor);
			if (stroke.contour.size() < 3 || stroke.ink.size() < 3)
				return check(false, "Paint keeps the hand and the sounding points");
			const auto middle = stroke.contour.size() / 2;
			const auto &point = stroke.contour[middle];
			const auto time = stroke.start + point.time * stroke.span();
			dragMouse(*roll, at(time, stroke.note + static_cast<int>(point.value)), at(time, key + 9));
			const auto reshaped = read();
			const auto &arch = reshaped.notes.front();
			check(arch.note == stroke.note && arch.contour.size() == stroke.contour.size() &&
				arch.contour[middle].value != point.value && arch.contour.back().value == stroke.contour.back().value &&
				arch.ink == stroke.ink, "a middle dot reshapes one pitch without losing the hand");
			check(processor->edits().move(false) && read().notes == one.notes, "undo restores the middle point");
			frames(editor);
			roll->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
			check(roll->keyPressed(juce::KeyPress('A')) && read().notes == one.notes && press(*roll, "Animate"),
				"borrow or click Animate without altering the music");
			const auto here = [&](double date) { return at(date, juce::roundToInt(roll->pitchOf(stroke, date))); };
			dragMouse(*roll, here(2.5), here(1.5));
			const auto wave = read();
			if (wave.notes.size() != 1 || !wave.flexible)
				return check(false, "a backwards sweep frees the middle of the stroke");
			const auto &animated = wave.notes.front();
			check(std::abs(animated.pinA - 0.25) < 0.02 && std::abs(animated.pinB - 0.75) < 0.02 &&
				animated.contour == stroke.contour && animated.ink == stroke.ink, "Animate keeps the two pins and the ink");
			const auto waveXml = data.toXml();
			dragMouse(*roll, here(2.0), here(2.0));
			check(read().notes == one.notes && !read().flexible, "a tap puts the line back at rest");
			check(processor->edits().move(false) && read().notes == wave.notes && processor->edits().move(false) &&
				read().notes == one.notes, "each wave gesture has one undo");
			frames(editor);
			dragMouse(*roll, at(4.01, key), at(5.95, key + 5));
			check(read().notes.size() == 2 && read().notes.back().flexible() && read().notes.back().pinB == 1.0,
				"Animate can draw a fresh flexible legato stroke");
			check(press(*roll, "Animate") && processor->edits().move(false) && read().notes == one.notes,
				"put the pencil down and undo the new stroke");
			frames(editor);
			for (int code : {'3', '5', '6', '8'})
				check(roll->keyPressed(juce::KeyPress(code)) && read().notes == one.notes, "borrowing an interval alone writes nothing");
			check(press(*roll, "Third") && press(*roll, "Fifth"), "combine two visible harmony pencils");
			dragMouse(*roll, at(4.01, key), at(5.95, key + 5));
			const auto linked = read();
			if (linked.notes.size() != 2 || linked.voices().notes.size() != 4)
				return check(false, "one gesture carries two derived voices alongside the unmodified line");
			const auto &parent = linked.notes.back();
			const auto &third = linked.voices().notes[2];
			const auto &fifth = linked.voices().notes[3];
			check(third.companion && fifth.companion && third.note > parent.note && fifth.note > third.note &&
				third.start == parent.start && third.contour.size() == parent.contour.size() && fifth.velocity == parent.velocity,
				"the linked voices share timing, dynamics and changes of direction");
			const auto linkedXml = data.toXml();
			check(press(*roll, "Third") && press(*roll, "Fifth"), "return to one voice");
			dragMouse(*roll, at(parent.start, parent.note), at(parent.start, parent.note + 4));
			const auto shiftedChord = read();
			check(shiftedChord.voices().notes.size() == 4 && shiftedChord.voices().notes[2].note != third.note &&
				shiftedChord.voices().notes[3].note != fifth.note, "changing a parent dot carries both companion voices");
			check(processor->edits().move(false) && read().notes == linked.notes && processor->edits().move(false) &&
				read().notes == one.notes, "the harmony follows the parent through undo");
			frames(editor);
			const auto origin = at(4.0, key), summit = at(6.0, key + 7), back = at(5.0, key + 2);
			const juce::ModifierKeys left(juce::ModifierKeys::leftButtonModifier);
			roll->mouseDown(mouse(*roll, origin, origin, left, 1, false));
			roll->mouseDrag(mouse(*roll, summit, origin, left, 1, true));
			juce::Thread::sleep(12);
			roll->mouseDrag(mouse(*roll, back, origin, left, 1, true));
			roll->mouseUp(mouse(*roll, back, origin, left, 1, true));
			const auto loop = read();
			const auto loopXml = data.toXml();
			if (loop.notes.size() != 3)
				return check(false, "Score stacks the two branches of a return");
			const auto &path = loop.notes[1].ink;
			check(path.size() >= 3 && path[0].quarter < path[1].quarter && path[1].quarter > path[2].quarter &&
				path[1].pitch > path[2].pitch && path[2].elapsed > path[1].elapsed, "a reversal and pause survive quantization");
			const auto tip = at(loop.notes[1].start + 0.1, loop.notes[1].note);
			dragMouse(*roll, tip, tip);
			check(press(*roll, "Sixth") && read().notes[1].harmony == (1u << 6) && read().notes[2].harmony == (1u << 6) &&
				read().notes.front().harmony == 0, "a sixth follows both branches of a selected return");
			check(processor->edits().move(false) && read().notes == loop.notes, "undo leaves both original branches");
			frames(editor);
			dragMouse(*roll, tip, tip);
			check(press(*roll, "Flow"), "read a selected stroke in the order of the hand");
			frames(editor);
			const auto flow = read();
			check(flow.notes.size() == 2 && flow.notes.back().flow && flow.notes.back().ink == path &&
				flow.notes.back().contour.size() > 2, "Flow unfolds the return as one moving line");
			check(press(*roll, "Score"), "restore horizontal time");
			frames(editor);
			check(read().notes == loop.notes, "the reversal survives a round trip through Flow");
			check(processor->edits().move(false) && read().notes == flow.notes && processor->edits().move(false) &&
				read().notes == loop.notes, "both readings can be undone");
			check(processor->edits().move(false) && read().notes == one.notes, "one undo removes the returning stroke");
			frames(editor);
			dragMouse(*roll, at(4.0, key), at(4.0, key + 9));
			check(read().notes.size() > 2, "a vertical stroke in Score gives the crossed scale steps their own voices");
			check(processor->edits().move(false) && read().notes == one.notes, "undo takes every vertical voice back");
			frames(editor);
			for (const auto *name : {"Force", "Hardness", "Cresc.", "Fade", "Accent", "Ghost"})
				check(button(*roll, name) != nullptr, "a labelled expression pencil is visible");
			check(roll->keyPressed(juce::KeyPress('F')) && read().notes == one.notes, "a shortcut alone changes no music");
			check(press(*roll, "Cresc."), "choose the crescendo pencil");
			dragMouse(*roll, at(4.01, key), at(5.98, key));
			const auto louder = read();
			if (louder.notes.size() != 9)
				return check(false, "one crescendo draws a detached line");
			check(louder.notes[1].velocity < louder.notes[4].velocity && louder.notes[4].velocity < louder.notes.back().velocity &&
				louder.notes.front() == one.notes.front() && !louder.detached, "a local crescendo leaves the previous stroke and brush untouched");
			frames(editor);
			const auto touch = at(louder.notes[1].start + 0.05, louder.notes[1].note);
			check(press(*roll, "Hardness"), "choose the contact pencil");
			dragMouse(*roll, touch, touch.translated(roll->x(1.8) - roll->x(0), -28.0f));
			const auto firmer = read();
			check(firmer.notes[1].contact > 0.5f && firmer.notes.back().contact > 0.5f &&
				firmer.notes.back().note == louder.notes.back().note && firmer.notes[1].velocity == louder.notes[1].velocity &&
				firmer.notes.front() == one.notes.front(), "a local hardness gesture keeps pitch and force");
			const auto firmXml = data.toXml();
			check(press(*roll, "Force"), "choose the force pencil");
			dragMouse(*roll, touch, touch.translated(0.0f, -30.0f));
			const auto stronger = read();
			check(stronger.notes[1].velocity > firmer.notes[1].velocity && stronger.notes[1].contact == firmer.notes[1].contact &&
				stronger.notes[1].note == firmer.notes[1].note, "force changes one attack without moving it");
			check(press(*roll, "Force"), "put down the pencil");
			check(processor->edits().move(false) && read().notes == firmer.notes && processor->edits().move(false) &&
				read().notes == louder.notes && processor->edits().move(false) && read().notes == one.notes, "each expression gesture has one undo");
			frames(editor);
			check(press(*roll, "Staccato"), "the detached brush is visible");
			dragMouse(*roll, at(5.98, key), at(4.01, key + 4));
			const auto two = read();
			check(two.detached && two.notes.size() == 9 && two.notes.back().brush == instrument::PhraseNote::Brush::Staccato &&
				two.notes[1].length < 0.25 && two.notes.front() == one.notes.front(), "a reversed drag paints eight short notes without changing the first line");
			auto *choice = named<KeyChoice>(*roll, "paint_key");
			if (!choice)
				return check(false, "Paint has a key selector");
			const int original = data.keyScale.load();
			choice->take(2, original);
			frames(editor);
			const auto shifted = read();
			check(shifted.notes.front().note == two.notes.front().note + 2 && shifted.notes.back().note == two.notes.back().note + 2,
				"changing the root moves both brush colours immediately");
			choice->take(0, 0);
			frames(editor);
			check(read().notes != two.notes, "the scale selector updates an existing drawing");
			check(processor->edits().move(false) && read().notes == shifted.notes && processor->edits().move(false) && read().notes == two.notes,
				"undoing scale and root restores both strokes exactly");
			frames(editor);
			check(processor->edits().move(false) && read().notes == one.notes, "one undo takes the whole stroke back");
			frames(editor);
			const float ruler = roll->getFrame().area.getY() - 12.0f;
			dragMouse(*roll, {roll->x(1.5), ruler}, {roll->x(2.5), ruler});
			press(*roll, "Staccato");
			const auto part = read();
			check(part.notes.size() == 6 && near(part.notes.front().end(), 1.5) && near(part.notes.back().start, 2.5) &&
				part.notes[1].brush == instrument::PhraseNote::Brush::Staccato && part.notes.back().brush == instrument::PhraseNote::Brush::Legato,
				"only the selected middle of a connected stroke breaks into attacks");
			check(processor->edits().move(false) && read().notes == one.notes, "undo joins the three pieces again");
			grmtest::VirtualKeyboard hands(*processor);
			const auto follow = [&](bool on)
			{
				everybodyFollows(*processor, on);
				hands.settle();
				return data.feel.enabled() == on;
			};
			check(!data.feel.enabled() && follow(true), "nobody follows in a new project, until the modules are asked to");
			check(press(editor, "Play"), "start listening to previews and MIDI");
			hands.wait(instrument::feel::JOIN_GAP + 0.1); // queued previews precede this isolated dab
			frames(editor);
			const auto dab = at(4.0, stroke.note);
			dragMouse(*roll, dab, dab);
			hands.wait(0.04);
			check(data.feel.attack(1, 1.0f) < 1.0f, "a live mouse preview reaches another track through the audio processor");
			check(processor->edits().move(false) && read().notes == one.notes, "a single dab can be undone");
			frames(editor);
			hands.wait(0.45);
			check(data.feel.attack(1, 1.0f) == 1.0f, "the preview was answered once before silent writing");
			processor->viewState().notesHeard.store(false);
			dragMouse(*roll, dab, dab);
			hands.wait(0.04);
			check(data.feel.attack(1, 1.0f) == 1.0f, "silent writing for later does not excite the ensemble");
			processor->viewState().notesHeard.store(true);
			check(processor->edits().move(false) && read().notes == one.notes, "silent writing leaves the original intact after undo");
			frames(editor);
			hands.down(60);
			hands.down(64);
			hands.wait(0.05);
			frames(editor);
			const auto down = data.feel.trace(0, 60);
			check(data.feel.attack(1, 1.0f) < 1.0f, "the MIDI entrance reaches the same accompanying track");
			check(down.start >= 0.0 && down.end < 0.0 && data.feel.trace(0, 64).start == down.start, "unarmed live keys leave simultaneous traces during playback");
			hands.pedal(true);
			hands.up(60);
			hands.up(64);
			hands.wait(0.05);
			const auto sustained = data.feel.trace(0, 60);
			check(sustained.lifted > down.start && sustained.end < 0.0, "pedal extends the line beyond the finger");
			hands.pedal(false);
			hands.wait(0.05);
			frames(editor);
			check(data.feel.trace(0, 60).end > sustained.lifted && read().notes == one.notes, "lifting ends the trace without writing notes");
			hands.down(60);
			hands.wait(0.03);
			const auto again = data.feel.trace(0, 60);
			check(again.start > down.start && again.end < 0.0, "a repeated key draws a fresh attack");
			int attacks = 0;
			data.feel.trail(0).visit(down.start, [&](const auto &) { ++attacks; });
			check(attacks == 3, "the first chord and repeated key coexist in live history");
			frames(editor);
			check(press(*roll, "Animate") && press(*roll, "Octave") && press(*roll, "Keep") && read().notes.size() == one.notes.size() + 3,
				"Keep copies overlapping live keys without replacing the written gesture");
			check(read().flexible && press(*roll, "Animate"), "a live phrase can inherit the wave pencil");
			check(read().voices().notes.size() == one.notes.size() + 6 && press(*roll, "Octave"),
				"Keep can give a live phrase an octave while protecting the original");
			check(processor->edits().move(false) && read().notes == one.notes && data.feel.trace(0, 60).start == again.start,
				"undoing Keep leaves the live source intact");
			check(follow(false), "bypass while a key is down");
			hands.wait(0.03);
			hands.up(60);
			hands.wait(0.03);
			check(data.feel.trace(0, 60).start < 0.0 && data.feel.attack(1, 1.0f) == 1.0f, "bypass clears the trace and restores the written onset");
			check(follow(true), "listening can resume in the same take");
			data.fromXml(*data.toXml());
			check(read().notes == one.notes, "a project remembers the original notes");
			data.fromXml(*loopXml);
			check(read().notes == loop.notes && read().notes[1].ink == path, "reopening preserves both branches with their pause and reversal");
			data.fromXml(*firmXml);
			check(read().notes == firmer.notes, "reopening preserves local hardness and force gradients");
			data.fromXml(*linkedXml);
			check(read().notes == linked.notes && read().voices().notes == linked.voices().notes, "opening a linked stroke builds its voices once");
			data.fromXml(*waveXml);
			check(read().notes == wave.notes && read().flexible, "reopening the project restores the pins without writing motion into the ink");
			return;
		}
		check(one.curve(instrument::LfoPitch).empty(), "a drone stroke leaves the Tune lane alone");
		roll->shiftPitch(key + 2.0 - roll->getFrame().low);
		dragMouse(*roll, at(2.5, key + 5), at(3.5, key + 6));
		const auto moved = read();
		check(moved.notes.size() == 1 && near(moved.notes.front().start, 2.0) && moved.notes.front().note == key + 1 &&
			moved.notes.front().contour == one.notes.front().contour, "after vertical scrolling the visible line moves with its bend while its base is out of sight");
		check(processor->edits().move(false) && read().notes == one.notes, "undo restores time, pitch and bends");
		frames(editor);
		dragMouse(*roll, at(2.0, key + 3), at(2.0, key + 3), 0, 2);
		dragMouse(*roll, at(2.0, key + 3), at(2.0, key + 5));
		const auto edited = read();
		check(edited.notes.size() == 1 && near(edited.notes.front().offset(2.0), 5.0) && near(edited.notes.front().start, 1.0), "a new point reshapes a stroke in place");
		dragMouse(*roll, at(3.0, key + 6), at(4.0, key + 6));
		const auto longer = read();
		check(longer.notes.size() == 1 && near(longer.notes.front().end(), 4.0) && near(longer.notes.front().offset(2.5), 5.0), "the edge stretches its curve");
		roll->keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
		frames(editor);
		check(question(editor) != nullptr && read().notes == longer.notes && answer(editor) && read().notes.empty(), "deleting a single stroke waits for confirmation");
	}

	void automation(bool drone)
	{
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("automation"));
		juce::PropertySet settings;
		instrument::ProjectManager project(*processor, settings);
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		auto &data = processor->getSequencerData();
		data.clearAll();
		if (!enterRoll(editor, 0, drone ? "Drone roll" : "Piano roll"))
			return check(false, "open a roll for automation");
		auto *rack = named<CurveRack>(editor, "Curves");
		auto *roll = named<PhraseRoll>(editor, "Phrase notes");
		if (!rack || !roll || roll->sings() != drone)
			return check(false, "the requested roll is in sight");
		const auto span = [roll] { return roll->getFrame().end - roll->getFrame().start; };
		const double wide = span();
		roll->grabKeyboardFocus();
		check(roll->keyPressed(juce::KeyPress('=', juce::ModifierKeys::shiftModifier, '+')) && span() < wide
			&& roll->keyPressed(juce::KeyPress('-')) && near(span(), wide), "keyboard zoom in both directions");
		if (drone)
		{
			const auto id = data.shown(0);
			auto phrase = data.phrases.edit(id);
			instrument::PhraseEvents::write(phrase, instrument::LfoToot, 2.0, 0.0f);
			data.phrases.set(id, phrase);
			frames(editor);
			const auto tag = [roll](double time) { return juce::Point<float>(roll->x(time + 0.25), roll->getFrame().area.getY() + 3.0f); };
			dragMouse(*roll, tag(2), tag(4));
			const auto moved = data.phrases.edit(id);
			const auto events = instrument::PhraseEvents::of(moved);
			check(events.size() == 1 && near(events.front().from, 4.0) && near(events.front().to, 4.5)
				&& moved.curve(instrument::LfoPitch) == phrase.curve(instrument::LfoPitch), "the toot moves by its tag without drawing pitch");
			check(processor->edits().move(false) && data.phrases.edit(id) == phrase, "one undo restores the entire event");
			frames(editor);
			check(processor->edits().move(true) && data.phrases.edit(id) == moved, "one redo moves the event again");
			frames(editor);
			dragMouse(*roll, tag(4), tag(2));
			const auto back = instrument::PhraseEvents::of(data.phrases.edit(id));
			check(back.size() == 1 && near(back.front().from, 2.0), "the tag moves back too");
			phrase.locked[instrument::LfoToot] = true;
			data.phrases.set(id, phrase);
			frames(editor);
			dragMouse(*roll, tag(2), tag(4));
			check(data.phrases.edit(id) == phrase, "a locked tag blocks both movement and pitch drawing");
		}
		constexpr int target = instrument::LfoTongue;
		rack->add(target);
		const auto lane = [&](int t) { return named<PhraseCurve>(*rack, "Phrase curve " + juce::String(t)); };
		auto *board = lane(target);
		if (!board)
			return check(false, "the automation board opens");
		const auto special = instrument::GestureShapes::of(target).front().name;
		check(board->shapesMenu && shapeAction(board->shapesMenu(), special), "the full editor still offers instrument shapes on right-click");
		auto *fullShapes = findVisible<CurveShapes>(*rack, [&](const auto &button) { return button.getParentComponent()->getY() == board->getY(); });
		check(fullShapes && clickWindow(*fullShapes, fullShapes->getLocalBounds().toFloat().getCentre(), 1)
			&& juce::Component::getCurrentlyModalComponent(), "the full editor opens the Shapes menu");
		juce::PopupMenu::dismissAllActiveMenus();
		frames(editor);
		board->grabKeyboardFocus();
		check(board->keyPressed(juce::KeyPress(juce::KeyPress::numberPadAdd)) && span() < wide
			&& board->keyPressed(juce::KeyPress(juce::KeyPress::numberPadSubtract)) && near(span(), wide), "the keypad zooms both boards together");
		const auto points = [&] { return data.phrases.edit(data.shown(0)).curve(target); };
		const auto at = [&](double t, float v) { return juce::Point<float>(board->x(t), board->getFrame().y(v)); };
		dragMouse(*board, at(2, 0.1f), at(10, 0.1f));
		dragMouse(*board, at(8, 0.3f), at(4, 0.9f));
		const auto ink = points();
		check(ink.size() == 4 && near(ink[1].value, 0.9) && near(ink[2].value, 0.3) && near(ink.front().value, 0.1) && near(ink.back().value, 0.1),
			  "right to left replaces both endpoints without reviving the former curve");
		const auto left = at(4, 0.9f);
		dragMouse(*board, left, left);
		check(points() == ink, "taking a point leaves the stroke intact");
		dragMouse(*board, left, at(5, 0.5f));
		check(points().size() == 4 && near(points()[1].time, 5) && near(points()[1].value, 0.5), "a point moves under the mouse");
		check(processor->edits().move(false) && points() == ink, "undo the point in one gesture");
		frames(editor);
		dragMouse(*board, at(3, 0.4f), at(9, 0.4f), juce::ModifierKeys::shiftModifier);
		dragMouse(*board, left, at(4.5, 0.8f));
		const auto moved = points();
		check(moved.size() == 4 && near(moved[1].time, 4.5) && near(moved[2].time, 8.5) && near(moved[2].value, 0.2)
			  && moved.front() == ink.front() && moved.back() == ink.back(), "drag a selected group without moving its neighbours");
		check(processor->edits().move(false) && points() == ink, "undo the group together");
		frames(editor);
		board->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
		dragMouse(*board, left, left);
		board->keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
		check(points() == ink && answer(editor) && points().size() == 3, "Delete asks before removing one selected point");
		check(processor->edits().move(false) && points() == ink, "restore a deleted point");
		frames(editor);
		const auto start = at(7, 0.8f);
		const juce::ModifierKeys held(juce::ModifierKeys::leftButtonModifier);
		board->mouseDown(mouse(*board, start, start, held, 1, false));
		for (auto p : {at(3, 0.6f), at(5, 0.2f)})
			board->mouseDrag(mouse(*board, p, start, held, 1, true));
		board->mouseUp(mouse(*board, at(5, 0.2f), start, held, 1, true));
		check(near(Phrase::valueAt(points(), 3, false), 0.6) && near(Phrase::valueAt(points(), 5, false), 0.2), "turning back keeps the new line behind the hand");

		for (int t = instrument::LfoTension; t <= instrument::LfoPan; ++t)
			rack->add(t);
		auto *list = named<juce::Viewport>(*rack, "Curve list");
		if (!list || !list->canScrollVertically())
			return check(false, "a long list scrolls");
		auto *top = lane(rack->listed().front());
		const auto centre = top->getLocalBounds().toFloat().getCentre();
		const double time = roll->getFrame().start;
		top->mouseWheelMove(mouse(*top, centre, centre, {}, 0, false), {0.0f, -0.5f, false, false, false});
		check(list->getViewPositionY() > 0 && roll->getFrame().start == time, "scrolling over automation leaves time alone");
		const int last = rack->listed().back();
		auto *bottom = lane(last);
		list->setViewPositionProportionately(0.0, 1.0);
		const auto clickFold = [&](const char *name)
		{
			auto *head = findVisible<PhraseCurveHead>(*rack, [&](const auto &h) { return h.getY() == bottom->getY(); });
			auto *button = head ? named<IconButton>(*head, name) : nullptr;
			return button && clickWindow(*button, button->getLocalBounds().toFloat().getCentre(), 1);
		};
		check(clickFold("Fold the curve") && rack->isFolded(last) && clickFold("Open the curve") && !rack->isFolded(last)
			  && bottom->getHeight() > 40 && list->getViewArea().contains(bottom->getBounds()), "the last curve reopens fully inside the viewport");

		roll->mouseWheelMove(mouse(*roll, {260.0f, 60.0f}, {}, juce::ModifierKeys::commandModifier, 0, false), {0.0f, 0.46875f, false, false, false});
		roll->zoomPitch(1.3, roll->getFrame().area.getCentreY());
		roll->shiftPitch(2.5);
		const auto saved = roll->getFrame();
		const juce::TemporaryFile file(instrument::ProjectManager::FILE_EXTENSION);
		if (drone)
			press(editor, "Close");
		if (!project.saveAs(file.getFile()))
			return check(false, "save the project with its roll framing");
		const auto restored = [&](const ui::PhraseFrame &f)
		{
			return near(f.start, saved.start) && near(f.end, saved.end) && std::abs(f.rowHeight() - saved.rowHeight()) < 0.01f
				&& std::abs(f.low + f.high - saved.low - saved.high) < 0.01;
		};
		roll->shiftPitch(-5.0);
		check(project.open(file.getFile()), "reload the file in place");
		frames(editor);
		if (drone)
			enterRoll(editor, 0);
		check(restored(roll->getFrame()), "the same pattern reloads its pitch and time zoom");
		GrmMonolithPluginEditor reopened(*processor);
		openAside(reopened);
		auto *again = enterRoll(reopened, 0) ? named<PhraseRoll>(reopened, "Phrase notes") : nullptr;
		check(again && restored(again->getFrame()), "a new window finds the same scale");
		press(reopened, "Close");
		frames(reopened);
		auto *laneRoll = named<LanePhrase>(reopened, "m1_lane_phrase");
		if (!laneRoll)
			return check(false, "the embedded roll opens");
		const auto enlarge = [](LanePhrase &lane)
		{
			if (auto *dock = lane.findParentComponentOfClass<SequencerDock>())
				pullMouse(dock->getEdge(), {0.0f, static_cast<float>(lane.getHeight() - 380)});
		};
		enlarge(*laneRoll);
		press(*laneRoll, "m1_fit_phrase");
		press(*laneRoll, "m1_zoom_in");
		auto &embedded = static_cast<PhraseRoll &>(laneRoll->board());
		embedded.shiftPitch(1.0);
		const auto framing = embedded.getFrame();
		const auto sameZoom = [&](const ui::PhraseFrame &f)
		{
			return near(f.start, framing.start) && near(f.end, framing.end) && std::abs(f.rowHeight() - framing.rowHeight()) < 0.01f
				&& std::abs(f.low + f.high - framing.low - framing.high) < 0.01;
		};
		laneRoll->selectCurve(target);
		auto *shapes = named<CurveShapes>(*laneRoll, "Curve shapes");
		if (!shapes || !shapes->isEnabled() || !shapeAction(shapes->menu(), special))
			return check(false, "the shared roll offers the same instrument shapes");
		check(clickWindow(*shapes, shapes->getLocalBounds().toFloat().getCentre(), 1)
			&& juce::Component::getCurrentlyModalComponent(), "the shared roll opens the Shapes menu");
		juce::PopupMenu::dismissAllActiveMenus();
		frames(reopened);
		const auto original = data.phrases.edit(data.shown(0));
		const auto rise = shapeAction(shapes->menu(), "Rise");
		if (!rise)
			return check(false, "the common shapes are available");
		rise();
		check(near(Phrase::valueAt(points(), original.length * 0.25, false), 0.25)
			&& near(Phrase::valueAt(points(), original.length * 0.75, false), 0.75)
			&& data.phrases.edit(data.shown(0)).notes == original.notes && embedded.isVisible(), "Rise writes the visible curve and leaves notes in place");
		check(processor->edits().move(false) && data.phrases.edit(data.shown(0)) == original, "a shape is one undo");
		frames(reopened);
		enlarge(*laneRoll);
		laneRoll->selectCurve(instrument::LfoPan);
		rise();
		check(data.phrases.edit(data.shown(0)) == original, "a menu opened before a parameter change cannot edit the new lane");
		laneRoll->selectCurve(target);
		auto locked = original;
		locked.locked[target] = true;
		data.phrases.set(data.shown(0), locked);
		frames(reopened);
		rise();
		check(!shapes->isEnabled() && data.phrases.edit(data.shown(0)) == locked, "a locked curve refuses even a previously opened menu");
		data.phrases.set(data.shown(0), original);
		frames(reopened);
		enlarge(*laneRoll);
		auto *grip = named<DockGrip>(*laneRoll, "m1_automation_divider");
		if (!grip)
			return check(false, "embedded automation can be resized");
		pullMouse(*grip, {0.0f, 32.0f});
		const int savedHeight = laneRoll->board().getHeight();
		laneRoll->selectCurve(instrument::NOTE_LANE);
		check(project.saveAs(file.getFile()), "save the embedded roll separately");
		laneRoll->selectCurve(target);
		pullMouse(*grip, {0.0f, -20.0f});
		check(laneRoll->board().getHeight() != savedHeight, "change the automation height after saving");
		laneRoll->selectCurve(instrument::NOTE_LANE);
		press(*laneRoll, "m1_zoom_in");
		check(!sameZoom(embedded.getFrame()) && project.open(file.getFile()), "change the embedded zoom and reopen the same project");
		frames(reopened);
		enlarge(*laneRoll);
		check(sameZoom(embedded.getFrame()), "the embedded roll reloads its scale at the same pattern");
		GrmMonolithPluginEditor next(*processor);
		openAside(next);
		frames(next);
		auto *fresh = named<LanePhrase>(next, "m1_lane_phrase");
		if (fresh)
			enlarge(*fresh);
		check(fresh && sameZoom(fresh->board().getFrame()), "the embedded roll keeps its scale in a fresh window");
		if (fresh)
		{
			fresh->selectCurve(target);
			check(fresh->board().getHeight() == savedHeight, "the project restores the dragged automation height");
			auto &lane = fresh->board();
			auto *choices = named<CurveShapes>(*fresh, "Curve shapes");
			if (!choices)
				return check(false, "Shapes returns with the curve");
			const auto &range = lane.getFrame();
			const double middle = (range.start + range.end) / 2.0;
			dragMouse(lane, {lane.x(middle - 1), 20.0f}, {lane.x(middle + 1), 20.0f}, juce::ModifierKeys::shiftModifier);
			const auto span = fresh->getSheet().stretch();
			const auto before = data.phrases.edit(data.shown(0));
			auto expected = before;
			instrument::GestureShapes::write(expected, target, instrument::GestureShapes::common().front(), span.first, span.second,
				fresh->getSheet().grid().barQuarters(), 0.0f, 1.0f);
			data.hostPlaying.store(true);
			const auto selectedRise = shapeAction(choices->menu(), instrument::GestureShapes::common().front().name);
			if (selectedRise)
				selectedRise();
			check(span.first > 0.0 && span.second < before.length && !(before == expected) && data.phrases.edit(data.shown(0)) == expected,
				"during playback the selected range alone takes the shape");
			check(fresh->getSheet().view().lane == instrument::NOTE_LANE, "selecting and shaping a stretch keeps the notes as the saved view");
			data.hostPlaying.store(false);
			lane.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
			const auto reset = shapeAction(choices->menu(), "Reset: give the knob back");
			if (reset)
				reset();
			check(!points().empty() && answer(next) && points().empty(), "Reset asks before clearing the movement");
		}
	}

	// The notes tell what they do, and are changed there: their velocity, and the knobs for as long as they last.
	void noteLooks()
	{
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("phrase-look"));
		GrmMonolithPluginEditor editor(*processor);
		openAside(editor);
		for (int i = 0; i < processor->getNumPrograms(); ++i)
			if (processor->getProgramName(i) == "Factory / Sitar")
				processor->setCurrentProgram(i);
		flushChanges();
		processor->prepareToPlay(48000.0, 512); // its bodies are solved
		auto &data = processor->getSequencerData();
		instrument::Phrase phrase;
		phrase.enabled = true;
		phrase.length = phrase.loopEnd = 16.0;
		phrase.notes = {{0.0, 4.0, 60, 0.9f}, {8.0, 4.0, 60, 0.9f}};
		data.phrases.set({0, 0}, std::move(phrase));
		frames(editor);
		check(press(editor, "m1_open_roll"), "the lane opens the roll");
		frames(editor);
		auto *roll = named<PhraseRoll>(editor, "Phrase notes");
		check(roll != nullptr && named<NoteTools>(editor, "Note tools") == nullptr, "no tools before a note is taken");
		if (roll == nullptr)
			return;
		const auto now = [&] { return data.phrases.edit({0, 0}); };
		const auto middle = [&](double quarter) { return juce::Point<float>(roll->x(quarter), roll->boundsOf({0.0, 1.0, 60, 1.0f}).getCentreY()); };
		dragMouse(*roll, middle(2.0), middle(2.0));
		frames(editor);
		auto *tools = named<NoteTools>(editor, "Note tools");
		auto *velocity = named<NumberDrag>(editor, "Note velocity");
		auto *force = named<NumberDrag>(editor, "Note knob " + juce::String(static_cast<int>(instrument::LfoForce)));
		auto *pitch = named<NumberDrag>(editor, "Note knob " + juce::String(static_cast<int>(instrument::LfoPitch)));
		check(tools != nullptr && velocity != nullptr && force != nullptr && pitch != nullptr, "a taken note shows what can be changed");
		if (velocity == nullptr || force == nullptr || pitch == nullptr)
		{
			std::printf("  %d chosen, tools %d, velocity %d, force %d, pitch %d\n", static_cast<int>(roll->chosen().size()), tools != nullptr, velocity != nullptr, force != nullptr, pitch != nullptr);
			return;
		}
		// How much ink stands on a column of the roll.
		const auto ink = [&](double quarter, float up = 0.0f)
		{
			const auto image = roll->createComponentSnapshot(roll->getLocalBounds());
			const auto row = roll->boundsOf({0.0, 1.0, 60, 1.0f}).translated(0.0f, -up * roll->getFrame().rowHeight());
			float sum = 0.0f;
			for (int y = static_cast<int>(row.getY()); y < static_cast<int>(row.getBottom()); ++y)
				sum += image.getPixelAt(static_cast<int>(roll->x(quarter)), y).getBrightness();
			return sum;
		};
		const float whole = ink(9.1);
		velocity->onPull(-4, false);
		velocity->onPull(-10, true);
		frames(editor);
		check(std::abs(now().notes[0].velocity - 0.4f) < 1e-4f && std::abs(now().notes[1].velocity - 0.9f) < 1e-6f && roll->chosen().size() == 1, "its velocity is pulled, and it stays taken");
		check(ink(1.1) < 0.9f * whole, "played softer, it is thinner and fainter");
		processor->edits().move(false);
		frames(editor);
		check(std::abs(now().notes[0].velocity - 0.9f) < 1e-6f && std::abs(ink(1.1) - whole) < 0.05f * whole, "the whole pull is undone at once");

		dragMouse(*roll, middle(2.0), middle(2.0));
		frames(editor);
		const float knob = instrument::GestureTargets::travel(instrument::LfoForce, processor->getAPVTS().getRawParameterValue("m1_force")->load());
		force->onPull(-6, true);
		frames(editor);
		const auto at = [&](int target, double t) { return instrument::Phrase::valueAt(now().curve(target), t, false); };
		check(std::abs(at(instrument::LfoForce, 1.0) - (knob - 0.3f)) < 1e-4f && std::abs(at(instrument::LfoForce, 4.0) - knob) < 1e-4f && std::abs(at(instrument::LfoForce, 9.0) - knob) < 1e-4f,
			  "its force is a curve for as long as it lasts, and the others keep the knob");
		check(ink(1.1) < 0.95f * ink(9.1), "which is seen on it");
		pitch->onType("2");
		frames(editor);
		check(std::abs(instrument::GestureTargets::value(instrument::LfoPitch, at(instrument::LfoPitch, 2.0)) - 2.0f) < 1e-3f && ink(2.0, 2.0f) > ink(10.0, 2.0f) + 1.0f, "two semitones up, it is drawn two rows higher");
		set(processor->getAPVTS(), "m1_loss", 0.01f);
		juce::Thread::sleep(400); // the bodies are solved again
		frames(editor);
		check(ink(11.8) < 0.8f * ink(8.4), "a body that loses more makes its notes fade");
	}
}

int main()
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("phrase-test"));
	GrmMonolithPluginEditor editor(*processor);
	openAside(editor);
	for (int i = 0; i < processor->getNumPrograms(); ++i)
		if (processor->getProgramName(i) == "Factory / Didgeridoo")
			processor->setCurrentProgram(i);
	flushChanges();

	auto &data = processor->getSequencerData();
	auto *track = named<TrackLane>(editor, "m1_track");
	if (!track || !enterRoll(editor, 0))
		return 1;
	auto *roll = named<PhraseRoll>(editor, "Phrase notes");
	auto *keys = named<PhraseKeys>(editor, "Phrase keys");
	auto *rack = named<CurveRack>(editor, "Curves");
	auto *length = named<juce::Label>(editor, "Phrase length");
	check(roll && keys && rack && length && data.phrases.enabled({0, 0}), "the track's button opens its phrase");
	if (!roll || !keys || !rack || !length)
		return 1;
	const auto now = [&] { return data.phrases.edit({0, 0}); };
	check(now().notes.empty() && near(now().length, 16.0) && now().chords, "without steps the roll is blank");
	data.editedScene.store(5);
	frames(editor);
	check(data.phrases.enabled({5, 0}) && data.phrases.edit({5, 0}).notes.empty(), "and so is a new scene, with the roll open");
	data.editedScene.store(0);
	data.phrases.set({0, 0}, [&] { auto p = now(); p.notes = {{0.0, 16.0, 48, 0.8f}}; p.arrange(); return p; }());
	frames(editor);
	bool hasTongue = false, hasJaw = false;
	const auto offered = rack->choices();
	for (juce::PopupMenu::MenuItemIterator i(offered); i.next();)
	{
		hasTongue |= i.getItem().text.startsWith("Tongue");
		hasJaw |= i.getItem().text.startsWith("Jaw");
	}
	check(hasTongue && hasJaw, "the didgeridoo's knobs are offered");

	// The notes.
	const auto rowY = [&](int note) { return roll->boundsOf({0.0, 1.0, note, 1.0f}).getCentreY(); };
	const auto noteAt = [&](double quarter, int note) { return juce::Point<float>(roll->x(quarter), rowY(note)); };
	const int drone = now().notes[0].note;
	check(std::abs(keys->rowOf(drone).getCentreY() + static_cast<float>(keys->getY()) - rowY(drone) - static_cast<float>(roll->getY())) < 0.6f, "the piano stands in front of the rows");
	dragMouse(*roll, noteAt(8.0, drone), noteAt(8.0, drone), 0, 2);
	const bool asks = now().notes.size() == 1 && question(editor) != nullptr;
	check(asks && answer(editor, "Cancel") && now().notes.size() == 1 && question(editor) == nullptr, "a double click asks before it removes a note, and a no keeps it");
	dragMouse(*roll, noteAt(8.0, drone), noteAt(8.0, drone), 0, 2);
	check(answer(editor) && now().notes.empty(), "a yes removes it");
	auto legacy = now();
	legacy.notes = {{0.0, 16.0, drone, 0.3f}, {0.0, 16.0, drone, 0.9f}};
	data.phrases.set({0, 0}, legacy);
	frames(editor);
	dragMouse(*roll, noteAt(8.0, drone), noteAt(8.0, drone), 0, 2);
	check(answer(editor) && now().notes.empty() && processor->edits().move(false) && now().notes == legacy.notes &&
		processor->edits().move(true) && now().notes.empty(), "delete a legacy stack, undo once and redo without a ghost");
	frames(editor);
	const int low = roll->getFrame().lowest() + 4;
	dragMouse(*roll, noteAt(1.1, low), noteAt(2.0, low), 0, 2);
	dragMouse(*roll, noteAt(0.1, low), noteAt(3.0, low), 0, 2);
	check(now().notes.size() == 3 && near(now().notes.front().end(), 1.0) && near(now().notes.back().start, 2.0),
		"piano drawing cannot pile a second attack over a note");
	check(processor->edits().move(false) && processor->edits().move(false) && now().notes.empty(), "each piano drag undoes once");
	frames(editor);
	dragMouse(*roll, noteAt(1.1, low), noteAt(2.0, low), 0, 2);
	check(now().notes.size() == 1 && near(now().notes[0].start, 1.0) && near(now().notes[0].end(), 2.0) && now().notes[0].note == low, "a double click writes one, and the drag gives its length");
	dragMouse(*roll, noteAt(4.1, low + 2), noteAt(5.0, low + 2), 0, 2);
	dragMouse(*roll, noteAt(4.4, low + 2), noteAt(4.4, low + 2));
	check(roll->chosen().size() == 1 && roll->chosen()[0].note == low + 2, "a click takes it");
	const auto key = [&](int code, int modifiers = 0) { return roll->keyPressed(juce::KeyPress(code, modifiers, 0)); };
	const auto has = [&](double start, double end, int note)
	{
		const auto p = now();
		return std::any_of(p.notes.begin(), p.notes.end(), [&](const auto &n) { return near(n.start, start) && near(n.end(), end) && n.note == note; });
	};
	key(juce::KeyPress::downKey);
	check(has(4.0, 5.0, low + 1), "the arrows move it by a semitone");
	key(juce::KeyPress::upKey, juce::ModifierKeys::shiftModifier);
	check(has(4.0, 5.0, low + 13), "with Shift by an octave");
	key(juce::KeyPress::rightKey);
	check(has(4.25, 5.25, low + 13) && roll->chosen().size() == 1, "sideways by a step of the grid, and it stays taken");
	processor->edits().move(false);
	check(has(4.0, 5.0, low + 13), "each is undone alone");
	flushChanges();
	dragMouse(*roll, noteAt(5.0, low + 13).translated(-2.0f, 0.0f), noteAt(7.0, low + 13));
	check(has(4.0, 7.0, low + 13), "its right edge stretches it");
	dragMouse(*roll, noteAt(4.0, low + 13).translated(2.0f, 0.0f), noteAt(3.0, low + 13));
	check(has(3.0, 7.0, low + 13), "and its left edge");
	roll->fitPitch();
	dragMouse(*roll, noteAt(0.5, low - 1), noteAt(8.0, low + 14), juce::ModifierKeys::shiftModifier);
	check(roll->chosen().size() == 2 && now().notes.size() == 2, "a frame takes several, with Shift");
	key(juce::KeyPress::escapeKey);
	auto *select = named<IconButton>(editor, "Select notes");
	if (select == nullptr)
		return 1;
	select->setToggleState(true, juce::sendNotificationSync);
	dragMouse(*roll, noteAt(0.5, low - 1), noteAt(8.0, low + 14));
	check(roll->chosen().size() == 2 && now().notes.size() == 2, "or while the button says so");
	select->setToggleState(false, juce::sendNotificationSync);
	dragMouse(*roll, noteAt(1.5, low), noteAt(2.5, low + 3));
	check(has(2.0, 3.0, low + 3) && has(4.0, 8.0, low + 16), "they move together");
	key('D', juce::ModifierKeys::commandModifier);
	check(now().notes.size() == 4 && has(8.0, 9.0, low + 3) && roll->chosen().size() == 2, "and are copied after themselves");
	// One click writes; the second one of a double click takes nothing back.
	const auto four = now();
	dragMouse(*roll, noteAt(12.1, low), noteAt(12.1, low));
	const bool one = now().notes.size() == 5 && has(12.0, 12.25, low);
	dragMouse(*roll, noteAt(12.1, low), noteAt(12.1, low), 0, 2);
	check(one && now().notes.size() == 5 && question(editor) == nullptr, "a click writes a note, a double click no less and no more");
	processor->edits().move(false);
	flushChanges();
	check(now() == four, "one undo takes it away");
	auto *lock = named<IconButton>(editor, "Lock notes");
	if (lock == nullptr)
		return 1;
	lock->setToggleState(true, juce::sendNotificationSync);
	const auto closed = now();
	dragMouse(*roll, noteAt(12.1, low), noteAt(13.0, low));
	dragMouse(*roll, noteAt(2.5, low + 3), noteAt(6.0, low));
	roll->keyPressed(juce::KeyPress('A', juce::ModifierKeys::commandModifier, 0));
	const auto all = roll->chosen().size();
	for (const int code : {juce::KeyPress::deleteKey, juce::KeyPress::upKey, juce::KeyPress::rightKey})
		key(code);
	key('D', juce::ModifierKeys::commandModifier);
	key('X', juce::ModifierKeys::commandModifier);
	key('V', juce::ModifierKeys::commandModifier);
	check(roll->displaysLock() && now() == closed && all == 4 && question(editor) == nullptr, "locked, the notes are taken and copied, and nothing changes them");
	lock->setToggleState(false, juce::sendNotificationSync);
	key('A', juce::ModifierKeys::commandModifier);
	key(juce::KeyPress::escapeKey);
	dragMouse(*roll, noteAt(8.2, low + 1), noteAt(13.0, low + 17), juce::ModifierKeys::shiftModifier);
	check(roll->chosen().size() == 2, "the copies are taken again");
	const auto full = now();
	check(key(juce::KeyPress::deleteKey) && answer(editor) && now().notes.size() == 2 && key(juce::KeyPress::deleteKey) && key(juce::KeyPress::upKey), "Delete removes them; nothing taken, the keys still do not reach the host");
	processor->edits().move(false);
	check(now() == full, "one undo gives them back");
	{
		const int shown = roll->getFrame().lowest() + 2;
		processor->prepareToPlay(48000.0, 480);
		const auto block = [&]
		{
			juce::AudioBuffer<float> audio(processor->getTotalNumOutputChannels(), 480);
			juce::MidiBuffer none;
			audio.clear();
			processor->processBlock(audio, none);
		};
		const auto sounds = [&](int note)
		{
			for (int voice = 0; voice < instrument::VOICE_POOL_SIZE; ++voice)
				if (juce::roundToInt(processor->roomNote(0, voice)) == note)
					return true;
			return false;
		};
		const juce::ModifierKeys left(juce::ModifierKeys::leftButtonModifier);

		// Every row is as high; the white keys share them evenly, and go on in front of the black ones like those of a piano.
		int black = shown;
		while (!PianoLayout::isBlack(black))
			++black;
		const auto row = [&](int note) { return roll->boundsOf({0.0, 1.0, note, 1.0f}).getHeight(); };
		check(near(row(black), row(black + 1)) && near(keys->keyOf(black).getHeight(), row(black)), "a black key is on its row, as high as any other");
		const int c = black - black % 12;
		const auto level = [](float a, float b) { return std::abs(a - b) < 0.01f; }; // px, of which nothing is seen
		check(level(keys->keyOf(c).getBottom(), keys->rowOf(c).getBottom()) && level(keys->keyOf(c + 4).getY(), keys->rowOf(c + 4).getY()) && level(keys->keyOf(c + 11).getY(), keys->rowOf(c + 11).getY()),
			  "the white ones meet the rows where two of them touch");
		bool shared = true;
		for (int note = c, last = -1; note <= c + 12; ++note)
			if (!PianoLayout::isBlack(note))
			{
				shared &= keys->keyOf(note).getHeight() > 1.6f * row(note) && (last < 0 || std::abs(keys->keyOf(last).getY() - keys->keyOf(note).getBottom()) < 0.01f);
				last = note;
			}
		check(shared, "with nothing between them, each more than a row and a half");
		processor->viewState().notesHeard.store(false); // the notes are written in silence, the piano is still one
		block();
		for (int i = 0; i < 1000 && (sounds(black) || sounds(black + 1)); ++i) // what was heard until here dies away
			block();
		const auto at = keys->rowOf(black).getCentre();
		keys->mouseDown(mouse(*keys, at, at, left, 1, false));
		frames(editor);
		block();
		check(sounds(black) && !sounds(black + 1), "a key of the piano is heard by the module of the phrase");
		check(keys->down(black) == 1.0f && keys->down(black + 1) == 0.0f, "the key played goes down, alone");
		keys->mouseUp(mouse(*keys, at, at, left, 1, false));
		for (int k = 0; k < 400 && sounds(black); ++k)
			block();
		frames(editor);
		check(keys->down(black) < 1.0f, "and comes back up");
	}

	// Notes that overlap: together, or one voice that slides from one to the other.
	{
		auto &sequence = processor->getSequencerData();
		const auto written = now();
		const int shown = roll->getFrame().lowest() + 2;
		auto chord = written;
		chord.chords = true;
		chord.notes = {{0.0, 4.0, shown, 0.8f}, {1.0, 2.0, shown + 4, 0.8f}};
		sequence.phrases.set({0, 0}, chord);
		sequence.heard[0].store(instrument::PatternId{0, 0}.index());
		sequence.phrasePositions[0].store(1.5);
		frames(editor);
		auto *together = named<juce::Button>(editor, "Chords");
		check(together != nullptr && together->isShowing() && together->getToggleState() && keys->down(shown) == 1.0f && keys->down(shown + 4) == 1.0f, "a chord has all its keys down, and its button is lit");
		if (together != nullptr)
		{
			together->setToggleState(false, juce::dontSendNotification);
			together->onClick();
			for (int i = 0; i < 60; ++i)
				frames(editor);
			check(!now().chords && now().notes.size() == 2 && keys->down(shown) < 1.0f && keys->down(shown + 4) == 1.0f, "its button makes one line of them, which slides: the last key alone is down");
			processor->edits().move(false);
			frames(editor);
			check(now().chords && together->getToggleState(), "one undo gives the chord back");
		}
		sequence.heard[0].store(-1); // the player has just stopped, and its place is still there
		frames(editor);
		sequence.phrasePositions[0].store(-1.0);
		sequence.phrases.set({0, 0}, written);
		frames(editor);
		check(now() == written, "the window goes through the moment the player stops");
	}

	// The grid of what was played.
	{
		auto &sequence = processor->getSequencerData();
		const auto written = now();
		const int row = roll->getFrame().lowest() + 2;
		auto hand = written;
		hand.chords = true;
		hand.quantize = {};
		hand.notes = {{1.06, 0.7, row, 0.8f}, {2.11, 0.7, row + 2, 0.8f}, {4.93, 0.7, row + 4, 0.8f}};
		sequence.phrases.set({0, 0}, hand);
		frames(editor);
		const auto played = now();
		const auto starts = [&](double a, double b, double c)
		{
			const auto notes = now().notes;
			return notes.size() == 3 && std::abs(notes[0].start - a) < 1e-4 && std::abs(notes[1].start - b) < 1e-4 && std::abs(notes[2].start - c) < 1e-4;
		};
		const auto choose = [&](const juce::String &what)
		{
			if (auto *choice = findVisible<juce::TextButton>(editor, [&](const auto &b) { return b.getButtonText() == what && dynamic_cast<Segments *>(b.getParentComponent()) != nullptr; }))
				choice->onClick();
			frames(editor);
		};
		auto *pill = named<MenuPill>(editor, "Quantize");
		check(pill != nullptr && pill->getChoice() == "As played", "nothing is brought to a grid unless it is asked");
		if (pill != nullptr)
		{
			dragMouse(*roll, noteAt(2.4, row + 2), noteAt(2.4, row + 2)); // it is chosen
			pill->onClick();
			frames(editor);
			auto *panel = named<QuantizePanel>(editor, "Quantize panel");
			check(panel != nullptr, "the button opens the grid beside it");
			choose("1/4");
			check(starts(1.0, 2.0, 5.0) && pill->getChoice() == "1/4" && roll->chosen().size() == 1 && roll->chosen().front() == now().notes[1], "each note goes to its place, and what was chosen stays chosen");
			auto *strength = named<juce::Slider>(editor, "Strength");
			check(strength != nullptr, "a knob says how far they go");
			if (strength != nullptr)
			{
				strength->onDragStart();
				for (const double v : {0.9, 0.7, 0.5})
					strength->setValue(v, juce::sendNotificationSync);
				strength->onDragEnd();
				frames(editor);
				check(starts(1.03, 2.055, 4.965) && pill->getChoice() == "1/4, 50 %", "half of the way leaves half of the hand's time, and the button says it");
				processor->edits().move(false);
				frames(editor);
				check(starts(1.0, 2.0, 5.0) && near(strength->getValue(), 1.0), "one undo for the whole turn, and the panel follows it");
			}
			if (auto *triplets = named<juce::Button>(editor, "Triplets"))
			{
				triplets->setToggleState(true, juce::dontSendNotification);
				triplets->onClick();
				frames(editor);
			}
			check(starts(4.0 / 3.0, 2.0, 14.0 / 3.0), "triplets are three in the time of two");
			choose("As played");
			check(now().notes == played.notes && pill->getChoice() == "As played", "and as played, they are where the hand put them");
			choose("1/4");
			auto *window = named<Popover>(editor, "Popover");
			if (window != nullptr)
				window->close();
			dragMouse(*roll, noteAt(2.4, row + 2), noteAt(3.4, row + 2), juce::ModifierKeys::commandModifier);
			frames(editor);
			const double put = now().notes[1].start;
			check(now().notes[1].placed && put > 2.8 && put < 3.2, "a note moved by the mouse is placed there");
			sequence.phrases.set({0, 0}, [&] { auto p = now(); p.locked[instrument::NOTE_LANE] = true; return p; }());
			frames(editor);
			check(!pill->isEnabled(), "locked notes have no grid to go to");
		}
		sequence.phrases.set({0, 0}, written);
		frames(editor);
	}

	// Two fingers on a pad, or a wheel.
	{
		const auto frame = [&]() -> const ui::PhraseFrame & { return roll->getFrame(); };
		const auto wheel = [&](juce::Component &over, float across, float up, int modifiers = 0)
		{
			juce::MouseWheelDetails turned{};
			turned.deltaX = across;
			turned.deltaY = up;
			const auto at = over.getLocalBounds().getCentre().toFloat();
			over.mouseWheelMove(mouse(over, at, at, modifiers, 0, false), turned);
		};
		roll->fitPitch();
		const auto start = frame();
		for (int part = 0; part < 100; ++part)
			wheel(*roll, 0.0f, -0.0046875f); // two notches, a hundredth at a time
		const double down = start.low - frame().low;
		check(down > 0.3 * start.rows() && down < 0.7 * start.rows() && near(frame().start, start.start) && near(frame().end, start.end), "two fingers go down the notes, from anywhere on them, and time stays");
		check(std::abs(keys->rowOf(60).getY() + static_cast<float>(keys->getY()) - roll->boundsOf({0.0, 1.0, 60, 1.0f}).getY() - static_cast<float>(roll->getY())) < 0.01f, "the piano goes with them, between two notes too");
		wheel(*keys, 0.0f, 0.46875f);
		check(near(frame().low, start.low), "the same over the piano, and back");
		roll->mouseWheelMove(mouse(*roll, {200.0f, 60.0f}, {}, juce::ModifierKeys::commandModifier, 0, false), {0.0f, 0.46875f, false, false, false});
		const auto close = frame();
		wheel(*roll, -0.234375f, 0.0f);
		const double along = frame().start - close.start;
		check(along > 0.05 * (close.end - close.start) && near(frame().low, close.low), "sideways they go along time");
		wheel(*roll, 0.0f, 0.234375f, juce::ModifierKeys::shiftModifier);
		check(near(frame().start, close.start) && near(frame().low, close.low), "and so does a wheel with Shift");

		// What the hand chose stays, and only what has just moved is brought in sight.
		for (int i = 0; i < 40; ++i)
			wheel(*roll, 0.0f, -0.234375f);
		check(near(frame().low, 0.0), "down to the lowest note");
		wheel(*roll, -0.234375f, 0.0f);
		check(near(frame().low, 0.0), "going along time does not bring the notes back");
		data.isPlaying.store(true);
		frames(editor);
		data.isPlaying.store(false);
		check(near(frame().low, 0.0), "nor does playing");
		roll->keyPressed(juce::KeyPress('A', juce::ModifierKeys::commandModifier, 0));
		const auto moving = roll->chosen();
		key(juce::KeyPress::upKey);
		bool seen = !moving.empty();
		for (const auto &n : roll->chosen())
			seen &= n.note >= frame().low && n.note + 1 <= frame().high;
		check(seen, "notes that move are brought in sight");
		key(juce::KeyPress::downKey);
		const auto left = frame();
		button(editor, "Close")->onClick();
		press(editor, "m1_phrase");
		check(near(frame().low, left.low) && near(frame().high, left.high), "a phrase is opened again where it was left");

		// The note of a step: a whole notch for a semitone.
		button(editor, "Close")->onClick();
		auto &step = data.steps(1)[0];
		step.gate.store(true);
		processor->viewState().module.store(1); // its track opens
		frames(editor);
		auto *lane = named<TrackLane>(editor, "m2_track");
		if (lane == nullptr)
			return missing(__LINE__);
		const int stood = step.note.load();
		const auto over = lane->noteBounds(0).getCentre();
		for (int part = 0; part < 10; ++part)
			lane->mouseWheelMove(mouse(*lane, over, over, {}, 0, false), {0.0f, 0.0234375f, false, false, false});
		check(step.note.load() == stood + 1, "two fingers on a step move it by a semitone, not by ten");
		lane->mouseWheelMove(mouse(*lane, over, over, {}, 0, false), {0.0f, -0.234375f, false, false, false});
		check(step.note.load() == stood, "a notch of a wheel by one");
		step.gate.store(false);
		processor->viewState().module.store(0);
		frames(editor);
		press(editor, "m1_phrase");
		press(editor, "Whole phrase");
	}

	// The curves.
	rack->add(instrument::LfoTongue);
	auto *board = named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoTongue)));
	check(board != nullptr, "the curve of a knob opens under the notes");
	if (board == nullptr)
		return 1;
	const auto tongue = [&] { return now().curve(instrument::LfoTongue); };
	const float top = 6.0f, bottom = static_cast<float>(board->getHeight()) - 5.0f;
	const auto at = [&](double quarter, float share) { return juce::Point<float>(board->x(quarter), bottom + (top - bottom) * share); };
	const auto valueAt = [&](double quarter) { return Phrase::valueAt(tongue(), quarter, false); };
	dragMouse(*board, at(4.0, 0.0f), at(8.0, 1.0f));
	check(tongue().size() >= 2 && valueAt(4.1) < 0.1f && valueAt(7.9) > 0.9f && std::abs(valueAt(6.0) - 0.5f) < 0.1f, "the mouse draws as soon as it touches the board");
	const auto drawn = tongue();
	dragMouse(*board, at(10.0, 0.3f), at(12.0, 0.3f));
	check(tongue().size() > drawn.size() && std::abs(valueAt(11.0) - 0.3f) < 0.08f && std::abs(valueAt(6.0) - 0.5f) < 0.1f, "a second stroke leaves the first alone");
	processor->edits().move(false);
	check(tongue() == drawn, "one undo for a whole stroke");
	flushChanges();
	dragMouse(*board, at(5.0, 0.5f), at(7.0, 0.5f), juce::ModifierKeys::shiftModifier);
	check(near(roll->getFrame().start, 0.0) && tongue() == drawn, "Shift selects a stretch without drawing");
	board->keyPressed(juce::KeyPress(juce::KeyPress::deleteKey));
	check(tongue() == drawn && answer(editor), "a movement goes after a yes too");
	check(near(valueAt(4.5), drawn.empty() ? 0.0 : Phrase::valueAt(drawn, 4.5, false)) || !tongue().empty(), "reset forgets the selected stretch only");
	board->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
	press(editor, "Delete the curve");
	check(answer(editor) && tongue().empty() && rack->listed().empty(), "the cross deletes the curve, and its line leaves");
	rack->add(instrument::LfoJaw);
	rack->add(instrument::LfoTongue);
	check(rack->listed().size() == 2, "two curves wait to be drawn, one under the other");
	const auto choices = rack->choices();
	std::vector<int> ticked;
	for (juce::PopupMenu::MenuItemIterator item(choices); item.next();)
		if (item.getItem().isTicked)
			ticked.push_back(item.getItem().itemID);
	check(ticked == std::vector<int>{instrument::LfoTongue}, "only the current curve is ticked");
	board = named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoTongue)));
	if (board == nullptr)
		return 1;
	dragMouse(*board, at(2.0, 0.2f), at(6.0, 0.8f));
	{
		const auto kept = tongue();
		const int open = board->getHeight(), notes = roll->getHeight();
		press(editor, "Fold the curve");
		frames(editor);
		check(rack->isFolded(instrument::LfoTongue) && board->isVisible() && 2 * board->getHeight() < open && roll->getHeight() > notes, "folded, a curve is a line, and the notes take the room");
		const auto place = board->getBounds().getCentre().toFloat();
		dragMouse(*rack, place, place);
		check(!rack->isFolded(instrument::LfoTongue) && board->getHeight() == open, "a click opens it again");
		auto *away = named<IconButton>(editor, "Put the curves away");
		auto *lock = named<IconButton>(editor, "Lock the curve");
		if (away == nullptr || lock == nullptr)
			return 1;
		lock->setToggleState(true, juce::sendNotificationSync);
		dragMouse(*board, at(1.0, 0.9f), at(7.0, 0.1f));
		press(editor, "Delete the curve");
		check(board->displaysLock() && tongue() == kept && question(editor) == nullptr, "locked, neither the pencil nor the cross touches it");
		lock->setToggleState(false, juce::sendNotificationSync);
		away->setToggleState(true, juce::sendNotificationSync);
		check(!board->isVisible() && rack->isVisible() && tongue() == kept, "all of them are put away at once, and still there");
		away->setToggleState(false, juce::sendNotificationSync);
		check(board->isVisible(), "and brought back");
		// Each has the height it is given, and the notes the rest.
		auto *other = named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoJaw)));
		auto *edge = named<DockGrip>(editor, "Curve edge " + juce::String(static_cast<int>(instrument::LfoTongue)));
		auto *panel = named<SequencerDock>(editor, "Sequencer dock");
		if (other == nullptr || edge == nullptr || panel == nullptr)
			return 1;
		const auto roomy = [&]
		{
			panel->getEdge().onDoubleClick();
			pullMouse(panel->getEdge(), {0.0f, -60.0f});
		};
		roomy();
		const int own = board->getHeight(), beside = other->getHeight(), shared = panel->getHeight() - roll->getHeight();
		pullMouse(*edge, {0.0f, -15.0f});
		check(board->getHeight() == own + 15 && other->getHeight() == beside && panel->getHeight() - roll->getHeight() == shared + 15, "its edge pulled, a curve is taller, and only the notes and the view give way");
		instrument::ViewState again;
		instrument::ViewMemory::fromXml(*instrument::ViewMemory::toXml(processor->viewState()), again);
		check(again.curveHeights[0][instrument::LfoTongue].load() == processor->viewState().curveHeights[0][instrument::LfoTongue].load() && again.curveHeights[0][instrument::LfoTongue].load() > 0, "the session keeps its height");
		pullMouse(*edge, {0.0f, -2000.0f});
		const int tall = panel->getHeight();
		check(roll->getHeight() >= 100 && other->getHeight() >= beside && board->getHeight() > own + 60, "however far, the notes stay in sight");
		pullMouse(*edge, {0.0f, 2000.0f});
		check(panel->getHeight() <= tall && board->getHeight() <= own && board->getHeight() > 40 && !rack->isFolded(instrument::LfoTongue), "and it is never crushed");
		edge->onDoubleClick();
		roomy();
		check(board->getHeight() == own && other->getHeight() == beside, "a double click gives the usual share back");
	}

	// Turning a knob brings its curve.
	if (auto *page = dynamic_cast<juce::Component *>(&editor))
	{
		// Give the instrument its usual space again after stretching the roll.
		if (auto *dock = roll->findParentComponentOfClass<SequencerDock>())
			dock->getEdge().onDoubleClick();
		showView(*processor, editor, instrument::MainView::Overview);
		auto *slider = named<juce::Slider>(*page, "m1_force");
		check(slider != nullptr && slider->onDragStart != nullptr, "the breath knob is in sight");
		if (slider != nullptr && slider->onDragStart)
		{
			slider->onDragStart();
			slider->onDragEnd();
			check(named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoForce))) != nullptr &&
					  named<PhraseCurve>(editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoTongue))) != nullptr,
				  "a knob in the hand brings its curve, beside the others");
		}
	}

	// Time.
	length->setText("40", juce::sendNotificationSync);
	check(near(now().length, 160.0) && near(now().loopEnd, 160.0), "a phrase of forty bars");
	const float width = static_cast<float>(roll->getWidth());
	const auto span = [&] { return roll->getFrame().end - roll->getFrame().start; };
	const double before = roll->getFrame().start + 0.25 * span(), wide = span();
	juce::MouseWheelDetails wheel{};
	wheel.deltaY = 0.2f;
	roll->mouseWheelMove(mouse(*roll, {0.25f * width, 60.0f}, {}, juce::ModifierKeys::commandModifier, 0, false), wheel);
	check(span() < wide && std::abs(roll->getFrame().start + 0.25 * span() - before) < 1e-6, "zooming keeps the moment under the pointer");
	auto *pull = dynamic_cast<NumberDrag *>(length->getParentComponent());
	if (pull == nullptr)
		return 1;
	const auto grip = pull->getLocalBounds().toFloat().getCentre();
	const double held = now().length, bar = data.trackGrid(0).barQuarters();
	dragMouse(*pull, grip, grip.translated(0.0f, -25.0f));
	check(near(now().length, held + 2.0 * bar), "pulled up, two bars more");
	dragMouse(*pull, grip, grip.translated(0.0f, 25.0f));
	check(near(now().length, held), "and down, as before");
	dragMouse(*pull, {grip.x, 1.0f}, {grip.x, 1.0f});
	check(near(now().length, held + bar), "the arrow above it adds one");
	length->setText("4", juce::sendNotificationSync);
	const auto fourBars = now();
	length->setText("1", juce::sendNotificationSync);
	check(!question(editor) && near(now().length, bar), "a shorter roll takes effect without a question");
	length->setText("4", juce::sendNotificationSync);
	check(now() == fourBars, "lengthening restores the music in the roll");

	// A take: the processor plays, a controller moves a knob, the record button of the top bar writes it.
	constexpr double rate = 48000.0;
	processor->setRateAndBufferSizeDetails(rate, 480);
	processor->prepareToPlay(rate, 480);
	const auto record = [&](int module, int target, int controller)
	{
		int index = 0;
		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (def.id == instrument::ParameterRegistry::modulePrefix(module) + instrument::ParameterRegistry::lfoTargetSuffix(target))
				processor->getMidiLearnManager().setMappedCC(index, controller);
			++index;
		}
		auto *button = named<IconButton>(editor, "Record");
		if (button == nullptr)
			return;
		button->onClick();
		data.isPlaying.store(true);
		juce::AudioBuffer<float> audio(processor->getTotalNumOutputChannels(), 480);
		for (int block = 0; block < 300; ++block)
		{
			juce::MidiBuffer messages;
			if (block >= 60 && block < 160)
				messages.addEvent(juce::MidiMessage::controllerEvent(1, controller, block - 60), 100);
			processor->processBlock(audio, messages);
			if (block % 20 == 0)
				processor->take().advance();
		}
		button->onClick();
		data.isPlaying.store(false);
		juce::MidiBuffer none;
		processor->processBlock(audio, none);
	};
	{
		const auto untouched = now();
		record(0, instrument::LfoJaw, 20);
		// Blocks 60 to 160 at 120 BPM: quarters 1.2 to 3.2.
		check(std::abs(Phrase::valueAt(now().curve(instrument::LfoJaw), 2.2, false) - 50.0f / 127.0f) < 0.03f && now().notes == untouched.notes, "a MIDI controller is recorded in its curve");
		processor->edits().move(false);
		check(now() == untouched, "one undo takes the whole take back");
	}
	{
		// The fourth module plays steps, and nobody opened it.
		data.steps(3)[0].gate.store(true);
		record(3, instrument::LfoForce, 21);
		const auto taken = data.phrases.get({0, 3});
		check(taken != nullptr && !taken->enabled && taken->automates && !taken->curve(instrument::LfoForce).empty() && taken->notes.empty(), "a module on its steps keeps them, with the curve over them");
		check(data.phrases.get({0, 1}) == nullptr && data.phrases.get({0, 2}) == nullptr, "a module nobody touched is left as it was");
	}

	// Closing, hiding, coming back.
	const auto kept = now();
	button(editor, "Close")->onClick();
	check(roll->findParentComponentOfClass<PhraseEditor>() != nullptr && !roll->isShowing() && now() == kept, "closing keeps everything");
	press(editor, "m1_phrase");
	press(editor, "Sequencer");
	press(editor, "Sequencer");
	check(now() == kept, "hiding the sequencer too");
	press(editor, "m1_phrase");
	auto *plays = named<MenuPill>(editor, "Roll");
	check(plays != nullptr && plays->getChoice() == "Piano roll", "the editor says that the track plays its notes");
	press(editor, "Roll");
	press(editor, "Use Steps");
	const auto &steps = data.steps(0);
	bool same = !data.phrases.enabled({0, 0}) && data.phrases.moves({0, 0}) && now().curves == kept.curves;
	for (const auto &n : kept.notes)
		if (n.start < 4.0)
			same &= steps[static_cast<std::size_t>(std::lround(n.start * 4.0))].gate.load() && steps[static_cast<std::size_t>(std::lround(n.start * 4.0))].note.load() == n.note;
	check(same && !kept.notes.empty(), "back on the steps, they hold the notes of the first bar, and the curves play on");
	processor->edits().move(false);
	check(data.phrases.enabled({0, 0}) && now() == kept, "undone at once");
	noteLooks();
	automation(false);
	automation(true);
	paintStrokes(false);
	paintStrokes(true);
	liveEnsemble();
	feelInput();
	writtenDaf();
	feelModules();
	feelDials();
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
