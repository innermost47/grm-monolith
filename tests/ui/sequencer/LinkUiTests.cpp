// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/Application.hpp"
#include <cstdio>
#include "support/stage/EditorHarness.hpp"
#include "widgets/home/HomePanel.h"
#include "widgets/sequencer/TransportBar.h"

namespace
{
	using namespace grmtest::editor;
	using namespace instrument;

	bool click(juce::Component &parent, const char *name)
	{
		auto *control = named<juce::Button>(parent, name);
		return control && clickWindow(*control, control->getLocalBounds().getCentre().toFloat(), 1);
	}

	int exercise(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings, LinkClock::create());
		auto &processor = *app.processor;
		auto &data = processor.getSequencerData();
		auto &clock = *processor.standalone()->link;
		constexpr double rate = 48000.0;
		constexpr int samples = 480;
		processor.setRateAndBufferSizeDetails(rate, samples);
		processor.prepareToPlay(rate, samples);
		GrmMonolithPluginEditor editor(processor);
		editor.setSize(1100, 700);
		openAside(editor);
		frames(editor);
		auto *bar = named<juce::Button>(editor, "Link");
		auto *play = named<juce::Button>(editor, "Play");
		auto *tempo = named<juce::Slider>(editor, "Tempo");
		auto *triplets = named<juce::Button>(editor, "T"); // the last one before the load
		auto *load = named<LoadView>(editor, "Load");
		if (!held(bar && !bar->getToggleState() && play && tempo && triplets && load && triplets->getRight() <= load->getX(), __LINE__))
			return 1;
		const auto home = [&] { return named<HomePanel>(editor, "Home"); };
		const auto close = [&] { editor.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey)); frames(editor); };
		if (!held(home() && press(*home(), "Sync") && click(*home(), "Ableton Link"), __LINE__))
			return 1;
		frames(editor);
		if (!held(bar->getToggleState() && clock.enabled() && !clock.syncTransport(), __LINE__))
			return 1;
		close();
		if (!held(click(editor, "Link") && !clock.enabled() && click(editor, "Link") && clock.enabled(), __LINE__))
			return 1;

		juce::MidiBuffer midi;
		juce::AudioBuffer<float> audio(2, samples);
		const auto block = [&]
		{
			audio.clear();
			processor.processBlock(audio, midi);
			midi.clear();
		};
		const auto wait = [&](auto ready)
		{
			for (int i = 0; i < 500; ++i)
			{
				block();
				frames(editor, 1);
				if (ready())
					return true;
				juce::Thread::sleep(10);
			}
			return false;
		};
		const auto space = [&] { return editor.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey)); };
		// Avoid changing the tempo of an unrelated session on the local network.
		juce::Thread::sleep(1500);
		data.metronome.store(true);
		if (const int connected = clock.peers(); connected != 0)
		{
			std::fprintf(stderr, "Link test stopped before transport start: %d external peer(s) connected.\n", connected);
			return 1;
		}
		if (!held(space(), __LINE__))
			return 1;
		block();
		if (!held(data.songPlace.load() == 0 && audio.getMagnitude(0, samples) > 0.0f && !clock.waiting.load() && click(editor, "Link"), __LINE__))
			return 1;
		block();
		if (!held(data.isPlaying.load() && data.songPlace.load() == 0 && click(editor, "Link"), __LINE__))
			return 1;
		block();
		if (!held(!clock.waiting.load() && space(), __LINE__))
			return 1;
		block();
		const auto file = folder.getChildFile("Local.grmproject");
		const double local = data.timing().tempo;
		if (!held(app.project().saveAs(file) && click(editor, "Link"), __LINE__))
			return 1;

		auto peer = LinkClock::create();
		peer->syncTransport(true);
		peer->enable(true, 146.0, false);
		std::atomic<bool> remote{false};
		const auto otherBlock = [&]
		{
			TransportState other{remote.load()};
			peer->advance(other, remote, rate, samples);
		};
		otherBlock();
		// Enabling discovery is asynchronous. Let the isolated leader run before joining it.
		// Sessions within 500 ms use random session IDs to break the tie.
		for (int i = 0; i < 200; ++i)
		{
			otherBlock();
			juce::Thread::sleep(10);
		}
		if (!held(!clock.enabled() && peer->peers() == 0 && std::abs(peer->tempo() - 146.0) < 0.1, __LINE__))
			return 1;
		if (!held(click(editor, "Link") && wait([&] { return clock.peers() == 1 && peer->peers() == 1; }), __LINE__))
			return 1;
		if (!held(wait([&] { return std::abs(tempo->getValue() - 146.0) < 0.1; }) && !data.isPlaying.load(), __LINE__))
		{
			std::printf("Peer %.2f BPM, clock %.2f BPM, slider %.2f BPM, playing %d\n", peer->tempo(), clock.tempo(), tempo->getValue(), static_cast<int>(data.isPlaying.load()));
			return 1;
		}
		tempo->setValue(132.0, juce::sendNotificationSync);
		if (!held(wait([&] { return std::abs(peer->tempo() - 132.0) < 0.1; }) && data.timing().tempo == local, __LINE__))
			return 1;
		peer->setTempo(720.0);
		if (!held(wait([&] { return std::abs(tempo->getValue() - 180.0) < 0.1; }), __LINE__))
			return 1;
		peer->setTempo(167.0);
		if (!held(wait([&] { return std::abs(tempo->getValue() - 167.0) < 0.1; }) && app.project().open(file), __LINE__))
			return 1;
		data.selectScene(1);
		frames(editor);
		if (!held(clock.enabled() && std::abs(tempo->getValue() - 167.0) < 0.1 && bar->getButtonText() == "Link 1", __LINE__))
			return 1;
		data.selectScene(0);
		remote.store(true);
		otherBlock();
		juce::Thread::sleep(120);
		block();
		remote.store(false);
		otherBlock();
		if (!held(!data.isPlaying.load() && press(editor, "Home") && home() && press(*home(), "Sync"), __LINE__))
			return 1;
		auto *status = named<juce::Label>(*home(), "Link session");
		if (!held(status && status->getText().contains("1 peer") && click(*home(), "Start Stop Sync") && clock.syncTransport(), __LINE__))
			return 1;
		close();
		block();
		remote.store(true);
		otherBlock();
		if (!held(wait([&] { return play->getToggleState() && data.songPlace.load() >= 0; }), __LINE__))
			return 1;
		if (!held(data.currentStep.load() == 0 && data.songPlace.load() == 0, __LINE__))
			return 1;
		remote.store(false);
		otherBlock();
		if (!held(wait([&] { return !play->getToggleState() && data.songPlace.load() < 0; }), __LINE__))
			return 1;

		// Just after the downbeat the next launch must wait. A second press cancels it.
		if (!held(space(), __LINE__))
			return 1;
		block();
		if (!held(clock.waiting.load() && data.songPlace.load() < 0 && space(), __LINE__))
			return 1;
		block();
		if (!held(!clock.waiting.load() && !data.isPlaying.load(), __LINE__))
			return 1;

		processor.getMidiLearnManager().learnButton(midibutton::Play, false);
		const auto pad = [&]
		{
			midi.addEvent(juce::MidiMessage::noteOn(1, 63, 0.9f), 0);
			midi.addEvent(juce::MidiMessage::noteOff(1, 63), 40);
			block();
			block();
		};
		pad();
		pad();
		if (!held(wait([&] { otherBlock(); return remote.load(); }), __LINE__))
			return 1;
		if (!held(space() && wait([&] { otherBlock(); return !remote.load() && !data.isPlaying.load(); }), __LINE__))
			return 1;
		if (!held(click(editor, "Play") && wait([&] { return data.songPlace.load() >= 1; }), __LINE__))
			return 1;
		const int position = data.songPlace.load();
		if (!held(click(editor, "Link"), __LINE__))
			return 1;
		block();
		frames(editor);
		if (!held(data.isPlaying.load() && data.songPlace.load() == position && std::abs(tempo->getValue() - local) < 0.1 && !clock.waiting.load(), __LINE__))
			return 1;
		if (!held(click(editor, "Link") && wait([&] { return clock.peers() == 1; }) && data.isPlaying.load(), __LINE__))
			return 1;
		peer->enable(false, 0, false);
		if (!held(wait([&] { return clock.peers() == 0 && bar->getButtonText() == "Link 0"; }) && data.isPlaying.load(), __LINE__))
			return 1;
		processor.releaseResources();
		processor.prepareToPlay(rate, samples);
		block();
		frames(editor);
		return held(!play->getToggleState() && bar->getToggleState() && data.songPlace.load() < 0 && click(editor, "Link") && !clock.enabled(), __LINE__) ? 0 : 1;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-link");
	folder.createDirectory();
	const int result = exercise(folder);
	folder.deleteRecursively();
	return result;
}
