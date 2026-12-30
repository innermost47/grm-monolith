// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/feel/AttackField.h"
#include "core/rolls/PhraseEdit.h"
#include "core/rolls/PhraseEvents.h"
#include "core/rolls/PhraseLine.h"
#include "core/projects/ProjectManager.h"
#include "core/sequencer/Quantizer.h"
#include "core/projects/StandaloneSession.h"
#include "core/projects/ViewMemory.h"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include <cstdio>

// Draws the picture of the README: a sitar phrase over tabla steps, in the real editor.
//   GrmScreenshot <file.png> [name=value ...]
// Names: view (0 to 6), module, topic, side, sequencer, keyboard, mixer, skin, skin1.., gesture1..: as
// a session keeps them (ViewMemory); the id of any parameter, with its value; preset (a factory name), play (seconds), frames (of the interface, with the sound that goes with them), width, height;
// alone=1: as the standalone application, with a few projects behind it; unsaved=1: over a session that was never saved; project: the name of the last one; press: buttons, by their names, one after the other between commas; take: the note to take in an open phrase, by its rank; bars: of each track, between commas; scroll: the notches the
// notes of an open phrase go up; drone=1: the first module plays a line; hand=1: chords as a hand plays them, brought to a grid.
// plugged=0.5: a guitar of that peak plays in the first input, with play and frames.
// hears=0.3: the Feel view as a source of that peak plays in the first input, closing its filter; named: the name of that input.
// animate=1: a painted line whose middle is free.
// livePaint=1: compare a drawn line with live keys and pedal in the first roll.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	if (argc < 2)
	{
		std::printf("usage: GrmScreenshot <file.png> [name=value ...]\n");
		return 1;
	}
	juce::XmlElement options("VIEW");
	for (int i = 2; i < argc; ++i)
	{
		const juce::String option(argv[i]);
		options.setAttribute(option.upToFirstOccurrenceOf("=", false, false), option.fromFirstOccurrenceOf("=", false, false));
	}
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	const auto folder = juce::File::createTempFile("grm-screenshot");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	for (int i = 0; i < processor->getNumPrograms(); ++i)
		if (processor->getProgramName(i) == "Factory / " + options.getStringAttribute("preset", "Sitar and Tabla"))
			processor->edits().choosePreset(i);

	juce::AudioDeviceManager devices;
	juce::PropertySet settings;
	if (options.getBoolAttribute("alone"))
	{
		processor->runAlone(devices, settings);
		auto &project = processor->standalone()->project;
		for (const auto &name : std::initializer_list<juce::String>{"Bells at noon", "Desert percussion", "Drone for two", options.getStringAttribute("project", "Cave session")})
		{
			project.start(instrument::ProjectStarts::all()[static_cast<std::size_t>(name.length() % 4)]);
			project.saveAs(folder.getChildFile(name).withFileExtension(project.FILE_EXTENSION));
		}
		if (options.getBoolAttribute("unsaved"))
			project.start(instrument::ProjectStarts::all()[1]);
	}

	auto &data = processor->getSequencerData();
	const auto steps = [&data](int track, std::initializer_list<std::pair<int, int>> strokes)
	{
		for (const auto &[step, note] : strokes)
		{
			auto &s = data.steps(track)[static_cast<std::size_t>(step)];
			s.gate.store(true);
			s.note.store(note);
			s.velocity.store(step % 4 == 0 ? 0.9f : 0.6f);
		}
	};
	const auto bars = juce::StringArray::fromTokens(options.getStringAttribute("bars", "1"), ",", {});
	for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
		data.patterns.write({0, t}).bars.store(bars[t % bars.size()].getIntValue());
	steps(2, {{0, 38}, {3, 40}, {6, 38}, {8, 41}, {11, 40}, {14, 43}});
	steps(3, {{0, 36}, {4, 37}, {8, 36}, {10, 36}, {12, 37}});
	instrument::Phrase phrase;
	instrument::PhraseEdit::resize(phrase, 16.0);
	phrase.enabled = phrase.loop = true;
	phrase.loopEnd = 16.0;
	phrase.notes = {{0.0, 3.0, 60, 0.8f}, {3.0, 1.0, 62, 0.7f}, {4.0, 3.5, 64, 0.9f}, {8.0, 2.0, 67, 0.8f}, {10.0, 2.0, 64, 0.7f}, {12.0, 4.0, 60, 0.8f}};
	phrase.curve(instrument::LfoForce) = {{0.0, 0.3f, 0.4f}, {4.0, 0.8f}, {7.0, 0.4f, -0.5f}, {10.0, 0.9f}, {13.0, 0.35f}, {16.0, 0.3f}};
	phrase.curve(instrument::LfoTension) = {{0.0, 0.5f}, {5.0, 0.5f, 0.3f}, {6.0, 0.58f}, {8.0, 0.5f}};
	if (options.getBoolAttribute("drone")) // a line, with a toot, a call and a silence
	{
		using instrument::PhraseLine;
		phrase.drone = true;
		PhraseLine::hold(phrase, 38, 0.8f);
		phrase.curve(instrument::LfoTension).clear();
		PhraseLine::write(phrase, {{1.0, 38.0}, {1.6, 39.0}, {2.4, 38.0}}, 0.0);
		PhraseLine::write(phrase, {{5.0, 38.0}, {6.0, 40.2}, {6.6, 39.8}, {7.0, 40.2}, {7.4, 39.8}, {9.0, 38.0}}, 0.0);
		PhraseLine::silence(phrase, 11.0, 11.5);
		instrument::PhraseEvents::write(phrase, instrument::LfoToot, 3.5, 0.0f);
		instrument::PhraseEvents::write(phrase, instrument::LfoCall, 9.0, 0.0f);
		instrument::PhraseEvents::write(phrase, instrument::LfoToot, 13.5, 0.0f);
	}
	if (options.getBoolAttribute("animate"))
	{
		grmtest::editor::set(processor->getAPVTS(), "m1_sequencer", 1.0f);
		phrase.paint = phrase.enabled = true;
		phrase.curve(instrument::LfoForce).clear();
		phrase.curve(instrument::LfoTension).clear();
		phrase.notes = {{0.0, 6.0, 60, 0.9f}, {6.5, 1.5, 64, 0.8f}, {8.0, 6.0, 62, 0.9f}};
		for (const std::size_t free : {std::size_t{0}, std::size_t{2}})
		{
			phrase.notes[free].contour = {{0.0, 0.0f}, {0.4, 3.0f}, {0.7, 2.0f}, {1.0, 5.0f}};
			phrase.notes[free].pinA = 0.15;
			phrase.notes[free].pinB = 0.8;
		}
	}
	if (options.getBoolAttribute("hand"))
	{
		phrase.chords = true;
		phrase.notes = {{0.07, 1.8, 48, 0.8f}, {0.04, 0.8, 60, 0.7f}, {1.09, 0.7, 64, 0.5f}, {1.93, 0.9, 67, 0.8f}, {2.04, 1.9, 43, 0.6f}, {3.06, 0.4, 65, 0.5f}, {3.45, 0.5, 64, 0.7f},
						{4.08, 1.9, 45, 0.8f}, {3.95, 0.9, 60, 0.6f}, {4.93, 0.5, 64, 0.5f}, {5.57, 0.5, 69, 0.8f}, {6.05, 1.8, 41, 0.7f}, {5.96, 1.8, 65, 0.6f}, {6.1, 1.7, 69, 0.6f}};
		phrase.quantize = {0.5, false, 0.8f};
		instrument::Quantizer::fit(phrase);
	}
	phrase.arrange();
	if (!options.getBoolAttribute("livePaint"))
		data.phrases.set({0, 0}, phrase);

	juce::AudioBuffer<float> audio(juce::jmax(2, processor->getTotalNumOutputChannels(), processor->getTotalNumInputChannels()), 512);
	juce::int64 heard = 0;
	const auto play = [&](double seconds)
	{
		juce::MidiBuffer midi;
		for (int i = 0; i < static_cast<int>(seconds * 48000.0 / 512.0); ++i)
		{
			for (int k = 0; k < audio.getNumSamples() && options.hasAttribute("plugged"); ++k, ++heard) // plucked twice a second, louder and louder
			{
				const double since = std::fmod(static_cast<double>(heard) / 48000.0, 0.5), grows = juce::jmin(1.0, 0.3 + static_cast<double>(heard) / 480000.0);
				audio.setSample(0, k, static_cast<float>(options.getDoubleAttribute("plugged") * grows * std::exp(-4.0 * since) * std::sin(1382.0 * since)));
				audio.setSample(1, k, audio.getSample(0, k));
			}
			processor->processBlock(audio, midi);
		}
	};
	for (int i = 0; i < options.getNumAttributes(); ++i)
		if (auto *parameter = processor->getAPVTS().getParameter(options.getAttributeName(i)))
			parameter->setValueNotifyingHost(parameter->convertTo0to1(options.getAttributeValue(i).getFloatValue()));
	if (options.hasAttribute("plugged"))
	{
		auto layout = processor->getBusesLayout();
		layout.inputBuses.getReference(0) = juce::AudioChannelSet::stereo();
		if (!processor->setBusesLayout(layout))
			std::printf("no input\n");
		grmtest::editor::set(processor->getAPVTS(), instrument::ParameterRegistry::modulePrefix(instrument::place::FIRST_INPUT) + instrument::input::SOURCE, instrument::input::source(0, true));
	}
	if (options.hasAttribute("play")) // as it is after that many seconds of the sequence
	{
		processor->setRateAndBufferSizeDetails(48000.0, 512);
		processor->prepareToPlay(48000.0, 512);
		auto &monitor = processor->inputMonitor(); // the musician has said that no speaker feeds it back
		monitor.connected("capture", monitor.revision());
		monitor.choose(true);
		play(0.1);
		juce::Thread::sleep(1500); // the solver
		data.isPlaying.store(true);
		play(options.getDoubleAttribute("play"));
	}
	instrument::ViewMemory::fromXml(options, processor->viewState());
	GrmMonolithPluginEditor editor(*processor);
	editor.setSize(options.getIntAttribute("width", Desk::WIDTH), options.getIntAttribute("height", Desk::HEIGHT));
	grmtest::editor::openAside(editor);
	if (options.hasAttribute("named"))
		processor->inputNames().set(instrument::place::FIRST_INPUT, options.getStringAttribute("named"));
	if (options.hasAttribute("hears"))
	{
		data.feel.listen(instrument::AttackField::EVERYONE);
		instrument::TransportState transport;
		transport.playing = true;
		data.feel.begin(transport, 48000.0);
		// Somebody plays Alpha and grows, a guitar joins, everybody stops: 38 seconds, with a part written on Gamma.
		const double loud = options.getDoubleAttribute("hears");
		for (int i = 0; i < 38 * 48000; ++i)
		{
			const double t = i / 48000.0;
			if (i % 12000 == 0)
			{
				data.feel.accent(2, i % 48000 == 0 ? 0.8f : 0.55f);
				if (t > 2.0 && t < 15.0)
					data.feel.touch(60, static_cast<float>(0.25 + 0.05 * t), 1u, false);
			}
			const double since = std::fmod(t, 0.375);
			const double v = t > 10.0 && t < 26.0 ? loud * std::exp(-8.0 * since) * (0.4 + 0.6 * std::sin(0.2 * (t - 10.0))) * std::sin(1382.0 * t) : 0.0;
			data.feel.collect(0, {v, v});
			data.feel.hear(i % 480);
			if (i % 480 == 479)
				data.feel.advance(480);
		}
	}
	if (options.getBoolAttribute("livePaint"))
	{
		data.clearAll();
		grmtest::editor::everybodyFollows(*processor, true);
		if (!enterRoll(editor, 0, "Paint roll"))
			return 1;
		auto *roll = named<PhraseRoll>(editor, "Phrase notes");
		if (!roll || !data.phrases.edit(data.shown(0)).paint)
			return 1;
		const auto &frame = roll->getFrame();
		const auto key = static_cast<int>(frame.low) + 4;
		const auto at = [&](double date, int pitch) { return juce::Point<float>(roll->x(date), frame.row(pitch).getCentreY()); };
		dragMouse(*roll, at(0.5, key), at(3.0, key + 7));
		grmtest::VirtualKeyboard hands(*processor);
		hands.wait(0.25);
		for (int step : {0, 3, 5, 7})
			hands.tap(key + step, 0.8f, 0.42, 0.18);
		hands.wait(0.7);
		hands.pedal(true);
		hands.down(key + 3);
		hands.down(key + 7);
		hands.wait(0.55);
		hands.up(key + 3);
		hands.up(key + 7);
		hands.wait(0.6);
		hands.pedal(false);
		hands.wait(0.2);
	}
	for (int i = 0; i < options.getIntAttribute("frames", 40); ++i) // no screen gives them there
	{
		if (i == 5 && options.hasAttribute("press"))
			for (const auto &name : juce::StringArray::fromTokens(options.getStringAttribute("press"), ",", {}))
				grmtest::editor::press(editor, name);
		if (auto *lane = named<TrackLane>(editor, "m1_track"); i == 8 && lane != nullptr && options.hasAttribute("step")) // its window
		{
			const auto at = lane->noteBounds(options.getIntAttribute("step")).getCentre();
			dragMouse(*lane, at, at);
		}
		if (auto *roll = named<PhraseRoll>(editor, "Phrase notes"); i == 10 && roll != nullptr && options.hasAttribute("scroll"))
			roll->mouseWheelMove(mouse(*roll, {}, {}, {}, 0, false), {0.0f, 0.234375f * static_cast<float>(options.getDoubleAttribute("scroll")), false, false, false});
		if (auto *roll = named<PhraseRoll>(editor, "Phrase notes"); i == 12 && roll != nullptr && options.hasAttribute("take"))
		{
			const auto at = roll->boundsOf(data.phrases.edit({0, 0}).notes[static_cast<std::size_t>(options.getIntAttribute("take"))]).getCentre();
			dragMouse(*roll, at, at);
		}
		flushChanges();
		if (options.hasAttribute("play"))
			play(1.0 / 60.0);
		editor.frame(100.0 + i / 60.0);
	}
	const auto image = editor.createComponentSnapshot(editor.getLocalBounds(), true, 1.0f);
	juce::MemoryOutputStream png;
	const auto file = juce::File::getCurrentWorkingDirectory().getChildFile(juce::String(argv[1]));
	const bool ok = juce::PNGImageFormat().writeImageToStream(image, png) && file.replaceWithData(png.getData(), png.getDataSize());
	folder.deleteRecursively();
	return ok ? 0 : 1;
}
