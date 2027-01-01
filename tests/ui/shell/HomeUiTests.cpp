// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/DemoSongs.h"
#include "support/stage/Application.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ModuleSounds.h"
#include "core/modules/ParameterRegistry.h"
#include "core/projects/ProjectManager.h"
#include "widgets/keys/ControllerMenu.h"
#include "widgets/modules/ModuleCard.h"
#include "widgets/home/HomePanel.h"
#include "widgets/home/RecentLine.h"

// The home of the instrument: a project keeps everything and comes back as it was, and nothing is lost without a word.
namespace
{
	using namespace grmtest::editor;
	using instrument::MainView;

	// To the rounding of a knob's travel.
	bool alike(const instrument::ModuleSound &a, const instrument::ModuleSound &b)
	{
		return a.values.size() == b.values.size() && std::all_of(a.values.begin(), a.values.end(), [&b](const auto &value)
		{
			return std::abs(value.second - b.values.at(value.first)) <= 1e-5f * std::max(1.0f, std::abs(value.second));
		});
	}

	// Every song has the same room on its page, however many they are.
	bool evenDemos(juce::Component &home)
	{
		std::vector<juce::Component *> lines;
		for (const auto &song : instrument::DemoSongs::all())
			if (auto *line = findVisible<juce::Button>(home, [&song](const auto &item) { return item.getName() == song.name; }))
				lines.push_back(line);
		return lines.size() == instrument::DemoSongs::all().size() && std::all_of(lines.begin(), lines.end(), [&](const auto *line)
		{
			return line->getHeight() == lines.front()->getHeight() && line->getHeight() >= 70 && line->getParentComponent()->getLocalBounds().contains(line->getBounds());
		});
	}

	int sendsClock()
	{
		using namespace instrument;
		MidiClock clock;
		std::vector<MidiPulse> pulses;
		const auto collect = [&](MidiPulse pulse) { pulses.push_back(pulse); };
		TransportState state{true, 0.0, 120.0};
		clock.render(state, 48000.0, 0, 317, 0.0, collect);
		clock.render(state, 48000.0, 317, 24000, 0.0, collect);
		state.bpm = 60.0;
		state.ppq = 0.5; // a new tempo at sample 24000, still one quarter from the start
		clock.render(state, 48000.0, 24000, 72000, 0.0, collect);
		state.playing = false;
		for (int i = 0; i < 2; ++i)
			clock.render(state, 48000.0, 0, 256, 1500.0, collect);
		if (!held(pulses.size() == 49 && pulses.back().tick == -1, __LINE__))
			return 1;
		for (int i = 0; i < 48; ++i)
		{
			const auto pulse = pulses[static_cast<std::size_t>(i)];
			const double expected = i < 24 ? i * 500.0 / 24 : 500.0 + (i - 24) * 1000.0 / 24;
			if (!held(pulse.tick == i && std::abs(pulse.milliseconds - expected) < 1e-6, __LINE__))
				return 1;
		}

		// The first Link downbeat is inside the buffer. Joining another phase must
		// neither replay the missing ticks nor wait out a backwards jump.
		pulses.clear();
		for (double ppq : {-0.05, 2.0, 1.0})
			clock.render({true, ppq, 120.0}, 48000.0, 0, ppq < 0 ? 1500 : 500, 0.0, collect);
		if (!held(pulses.size() == 3 && pulses[0].tick == 0 && pulses[1].tick == 48 && pulses[2].tick == 24, __LINE__))
			return 1;

		juce::PropertySet settings;
		const MidiDevice first{"usb", "Synth"}, second{"virtual", "Synth"}, busy{"busy", "Busy"};
		std::atomic<int> starts{0}, stops{0}, ticks{0}, resumes{0}, pointers{0};
		const auto open = [&](const juce::String &id) -> MidiSync::Send
		{
			if (id == busy.id)
				return {};
			return [&](const juce::MidiMessage &message)
			{
				if (message.isMidiStart()) ++starts;
				if (message.isMidiStop()) ++stops;
				if (message.isMidiClock()) ++ticks;
				if (message.isMidiContinue()) ++resumes;
				if (message.isSongPositionPointer() && message.getSongPositionPointerMidiBeat() == 4) ++pointers;
			};
		};
		const auto waitFor = [](const std::atomic<int> &count, int goal)
		{
			for (int i = 0; i < 500 && count.load() < goal; ++i)
				juce::Thread::sleep(2);
			return count.load() == goal;
		};
		{
			MidiSync sync(settings, open);
			sync.update({first, second, busy});
			if (!held(sync.selected().isEmpty(), __LINE__))
				return 1;
			sync.select(first);
			sync.select(second);
			sync.select(busy);
			if (!held(sync.connected(first) && sync.connected(second) && !sync.connected(busy), __LINE__))
				return 1;
			sync.render({true, 0.0, 120.0}, 48000.0, 0, 24000, 0.0);
			if (!held(waitFor(ticks, 48) && starts == 2, __LINE__))
				return 1;
			sync.update({second});
			sync.update({first, second});
			sync.render({true, 1.0, 120.0}, 48000.0, 0, 500, 0.0);
			sync.stop();
			if (!held(waitFor(stops, 3) && resumes == 1 && pointers == 1 && ticks == 50, __LINE__))
				return 1;
			sync.select(second);
			sync.transport(false);
		}
		MidiSync restored(settings, open);
		restored.update({first, second});
		restored.render({true, 0.0, 120.0}, 48000.0, 0, 500, 0.0);
		return held(!restored.transport() && restored.connected(first) && !restored.selected(second) &&
					waitFor(ticks, 51) && starts == 2, __LINE__) ? 0 : 1;
	}

	// JUCE restores the last song before the standalone discovers the controllers, unlike File > Open.
	int lastSongMidi(const juce::File &folder)
	{
		using namespace instrument;
		namespace mb = instrument::midibutton;
		const MidiDevice absent{"old-pads", "Saved pads"}, keys{"keys-1", "Test keyboard"}, other{"keys-2", "Test keyboard port 2"};
		const MidiDevice moved{"another-usb-port", keys.name}, duplicate{"duplicate", keys.name};
		const auto file = folder.getChildFile("Keyboard.grmproject");
		juce::PropertySet settings;
		constexpr int block = 256;
		const auto prepare = [block](Application &app)
		{
			app.processor->setRateAndBufferSizeDetails(48000.0, block);
			app.processor->prepareToPlay(48000.0, block);
		};
		const auto send = [block](Application &app, const MidiDevice &from, int channel, int note, bool down)
		{
			auto msg = down ? juce::MidiMessage::noteOn(channel, note, 1.0f) : juce::MidiMessage::noteOff(channel, note);
			msg.setTimeStamp(juce::Time::getMillisecondCounterHiRes() * 0.001);
			app.processor->standalone()->controllers.receive(from.id, msg);
			juce::AudioBuffer<float> audio(2, block);
			audio.clear();
			juce::MidiBuffer midi;
			app.processor->processBlock(audio, midi);
		};
		{
			Application app(folder, settings);
			prepare(app);
			app.processor->standalone()->controllers.update({keys, other, absent});
			auto &learn = app.processor->getMidiLearnManager();
			learn.learnButton(mb::Play, false);
			send(app, absent, 10, 36, true);
			learn.learnButton(mb::Launch + 1, false);
			send(app, keys, 1, 95, true);
			app.project().keep();
		}
		{
			Application app(folder, settings);
			prepare(app);
			auto &ports = app.processor->standalone()->controllers;
			ports.update({other, keys});
			auto &learn = app.processor->getMidiLearnManager();
			auto &track = app.processor->getSequencerData().tracks[1];
			const bool before = track.requested.load();
			send(app, other, 1, 95, true);
			send(app, keys, 2, 95, true);
			if (!held(track.requested.load() == before, __LINE__))
				return 1;
			send(app, keys, 1, 95, true);
			send(app, keys, 1, 95, false);
			if (!held(track.requested.load() != before, __LINE__))
				return 1;
			learn.learnButton(mb::Launch + 2, false);
			send(app, keys, 1, 96, true);
			if (!held(learn.buttons().padOf(mb::Launch + 2).endsWith(keys.name), __LINE__))
				return 1;
			learn.startLearn(app.state().getParameter("m1_pan")->getParameterIndex());
			send(app, keys, 1, 97, true);
			send(app, keys, 1, 97, false);
			if (!held(app.project().saveAs(file), __LINE__))
				return 1;
		}
		Application app(folder, settings);
		prepare(app);
		auto &ports = app.processor->standalone()->controllers;
		ports.update({moved, other});
		auto &track = app.processor->getSequencerData().tracks[2];
		const bool before = track.requested.load();
		send(app, moved, 1, 96, true);
		if (!held(track.requested.load() != before, __LINE__))
			return 1;
		send(app, moved, 1, 97, true);
		if (!held(app.state().getParameter("m1_pan")->getValue() == 1.f, __LINE__))
			return 1;
		send(app, moved, 1, 97, false);
		if (!held(app.state().getParameter("m1_pan")->getValue() == 0.f, __LINE__))
			return 1;
		ports.update({duplicate, moved});
		send(app, moved, 1, 96, true);
		if (!held(track.requested.load() != before && app.project().open(file), __LINE__))
			return 1;
		ports.update({duplicate, keys});
		const bool opened = track.requested.load();
		send(app, duplicate, 1, 96, true);
		if (!held(track.requested.load() == opened, __LINE__))
			return 1;
		send(app, keys, 1, 96, true);
		return held(track.requested.load() != opened, __LINE__) ? 0 : 1;
	}

	int checksInputGate(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		auto &processor = *app.processor;
		auto &monitor = processor.inputMonitor();
		auto layout = processor.getBusesLayout();
		layout.inputBuses.set(0, juce::AudioChannelSet::stereo());
		if (!held(processor.setBusesLayout(layout), __LINE__))
			return 1;
		set(app.state(), instrument::ROOM_ON_ID, 0.0f);
		set(app.state(), "m7_source", 1.0f);
		set(app.state(), "coup_1_7", 1.0f);
		constexpr int block = 256;
		processor.setRateAndBufferSizeDetails(48000.0, block);
		processor.prepareToPlay(48000.0, block);
		juce::AudioBuffer<float> audio(2, block);
		juce::MidiBuffer midi;
		const auto peak = [&]
		{
			float level = 0.0f;
			for (int b = 0; b < 10; ++b)
			{
				audio.clear();
				for (int i = 0; i < block; ++i)
					audio.setSample(0, i, 0.25f * static_cast<float>(std::sin((i + b * block) * 0.0576)));
				processor.processBlock(audio, midi);
				level = std::max(level, audio.getMagnitude(0, block));
			}
			return level;
		};
		monitor.connected("Line", monitor.revision());
		const bool silent = peak() == 0.0f;
		monitor.choose(true);
		const bool heard = peak() > 0.0f;
		processor.releaseResources();
		processor.prepareToPlay(48000.0, block);
		const bool waiting = peak() == 0.0f;
		monitor.connected("Microphone", monitor.revision());
		const bool changed = peak() == 0.0f;
		std::printf("gate silent %d heard %d waiting %d changed %d\n", silent, heard, waiting, changed);
		processor.releaseResources();
		return held(silent && heard && waiting && changed, __LINE__) ? 0 : 1;
	}

	int monitorsProject(const juce::File &folder)
	{
		juce::PropertySet settings;
		const auto on = folder.getChildFile("Line in.grmproject"), off = folder.getChildFile("No return.grmproject");
		const juce::String first("ASIO & interface 1 / lines 1+2"), second("ASIO & interface 2 / lines 1+2");
		{
			Application app(folder, settings);
			auto &monitor = app.processor->inputMonitor();
			auto &project = app.project();
			monitor.choose(true);
			if (!held(!monitor.enabled() && !monitor.available() && project.saveAs(off), __LINE__))
				return 1;
			monitor.connected(first, monitor.revision());
			if (!held(!monitor.enabled() && monitor.available(), __LINE__))
				return 1;
			monitor.choose(true);
			if (!held(monitor.enabled() && project.isModified() && project.saveAs(on) && !project.isModified(), __LINE__))
				return 1;
			if (!held(project.open(off) && !monitor.enabled() && project.open(on) && monitor.enabled(), __LINE__))
				return 1;
			const auto old = monitor.revision();
			monitor.suspend();
			monitor.connected(first, old);
			if (!held(!monitor.enabled() && !monitor.available(), __LINE__))
				return 1;
			monitor.connected(second, monitor.revision());
			if (!held(!monitor.enabled() && monitor.pending() && project.open(on) && !monitor.enabled(), __LINE__))
				return 1;
			monitor.choose(true);
			if (!held(monitor.enabled() && project.isModified(), __LINE__))
				return 1;
			monitor.suspend();
			monitor.connected({}, monitor.revision());
			if (!held(!monitor.enabled() && !monitor.available(), __LINE__))
				return 1;
			project.keep();
		}
		Application reopened(folder, settings);
		auto &monitor = reopened.processor->inputMonitor();
		if (!held(!monitor.enabled() && monitor.pending(), __LINE__))
			return 1;
		monitor.connected(second, monitor.revision());
		if (!held(monitor.enabled(), __LINE__))
			return 1;
		reopened.project().start(instrument::ProjectStarts::all().front());
		return held(!monitor.enabled() && !monitor.pending(), __LINE__) ? 0 : 1;
	}

	int keepsEverything(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		auto &project = app.project();
		auto &data = app.processor->getSequencerData();
		auto &view = app.processor->viewState();
		if (!held(project.name() == "Untitled" && !project.hasFile() && !project.isModified() && project.recent().empty(), __LINE__))
			return 1;
		const auto before = juce::Time::getMillisecondCounterHiRes();
		for (int i = 0; i < 20; ++i)
			project.isModified();
		std::printf("  a look at the project takes %.2f ms\n", (juce::Time::getMillisecondCounterHiRes() - before) / 20.0);

		set(app.state(), "m1_hardness", 0.75f);
		set(app.state(), instrument::SEQ_MIDI_MODE_ID, 1.0f);
		data.steps(1)[3].gate.store(true);
		data.steps(1)[3].note.store(67);
		app.processor->getMidiLearnManager().setMappedCC(5, 21);
		view.view.store(static_cast<int>(MainView::Room));
		view.look.skin.store(instrument::SkinMoss);
		const auto file = folder.getChildFile("Cave session.grmproject"), other = folder.getChildFile("Other.grmproject");
		if (!held(project.isModified() && project.saveAs(file) && !project.isModified() && project.name() == "Cave session", __LINE__))
			return 1;
		view.view.store(static_cast<int>(MainView::Focus));
		if (!held(!project.isModified(), __LINE__)) // to look elsewhere changes nothing
			return 1;
		view.look.skin.store(instrument::SkinNight);
		if (!held(project.isModified(), __LINE__))
			return 1;
		view.look.skin.store(instrument::SkinMoss);
		view.view.store(static_cast<int>(MainView::Room));
		data.steps(1)[3].gate.store(false);
		if (!held(project.isModified(), __LINE__))
			return 1;
		data.steps(1)[3].gate.store(true);

		// Every start is what it says, on a clean desk: what the controllers of the last project had learned is gone too.
		for (const auto &start : instrument::ProjectStarts::all())
		{
			project.start(start);
			flushChanges();
			if (!start.instruments.front().preset)
				for (int m = 0; m < instrument::NUM_MODULES; ++m)
					for (int i = m + 1; i < instrument::input::visible; ++i)
						if (!held(app.read(instrument::ParameterRegistry::couplingId(m, instrument::input::placeAt(i)).c_str()) == 0.f, __LINE__))
							return 1;
			app.processor->syncSceneSound();
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
			{
				const auto &from = start.instruments[static_cast<std::size_t>(m)];
				const auto prefix = instrument::ParameterRegistry::modulePrefix(m);
				const auto sound = from.preset != nullptr ? instrument::ModuleSounds::ofPreset(from.preset, from.module) : std::nullopt;
				if (!held((from.preset != nullptr) == sound.has_value(), __LINE__))
					return 1;
				const float body = app.read((prefix + "geom").c_str());
				if (!held(sound ? body > 0.0f && alike(*sound, instrument::ModuleSounds::capture(app.state(), m)) : (m == 0 ? body == instrument::power::FIRST_BODIES[m] : body == 0.0f), __LINE__))
				{
					std::printf("  %s, module %d\n", start.name, m + 1);
					return 1;
				}
			}
			if (!held(!project.isModified() && !project.hasFile() && !data.steps(1)[3].gate.load() && app.read(instrument::SEQ_MIDI_MODE_ID) == 0.0f &&
						  app.processor->getMidiLearnManager().linkedCount() == 0 && view.shown() == MainView::Overview && view.look.skin.load() == 0 && !app.processor->getPresetManager().isDirty(), __LINE__))
				return 1;
		}
		if (!held(project.saveAs(other) && project.recent().size() == 2 && project.recent()[0].file == other && project.recent()[1].file == file, __LINE__))
			return 1;
		const auto recent = project.recent();
		if (!held(recent[0].bodies == 15u && recent[1].view == MainView::Room, __LINE__))
			return 1;

		// Back, to the hair.
		if (!held(project.open(file), __LINE__))
			return 1;
		flushChanges();
		app.processor->syncSceneSound();
		if (!held(std::abs(app.read("m1_hardness") - 0.75f) < 1e-6f && app.read(instrument::SEQ_MIDI_MODE_ID) == 1.0f && data.steps(1)[3].gate.load() && data.steps(1)[3].note.load() == 67 &&
					  view.shown() == MainView::Room && view.look.skin.load() == instrument::SkinMoss && !project.isModified() && project.name() == "Cave session", __LINE__))
			return 1;

		// The same without its view, but never without its look.
		view.view.store(static_cast<int>(MainView::Gestures));
		view.look.skin.store(instrument::SkinNight);
		project.keepView(false);
		if (!held(project.open(file) && view.shown() == MainView::Gestures && view.look.skin.load() == instrument::SkinMoss, __LINE__))
			return 1;
		project.keepView(true);

		// Not a project: nothing moves.
		const auto wrong = folder.getChildFile("Wrong.grmproject");
		wrong.replaceWithText("<SONG/>");
		if (!held(!project.open(wrong) && !project.open(folder.getChildFile("Nowhere.grmproject")) && project.name() == "Cave session" && !project.isModified(), __LINE__))
			return 1;

		// A state saved by the menu of the older releases: its sound comes, its file is left alone.
		juce::MemoryBlock state;
		app.processor->getStateInformation(state);
		const auto older = folder.getChildFile("Older.state");
		older.replaceWithData(state.getData(), state.getSize());
		if (!held(project.open(older) && !project.hasFile() && !project.isModified() && data.steps(1)[3].gate.load() && project.open(file), __LINE__))
			return 1;

		// The application starts again: its state comes from its settings, and it still knows the file.
		set(app.state(), "m1_hardness", 0.25f);
		project.keep();
		{
			juce::PropertySet copy(settings);
			Application again(folder, copy);
			if (!held(again.project().name() == "Cave session" && again.project().isModified() && std::abs(again.read("m1_hardness") - 0.25f) < 1e-6f, __LINE__))
				return 1;
		}
		other.deleteFile();
		return held(project.recent().size() == 1, __LINE__) ? 0 : 1; // a file that is gone is not offered
	}

	int window(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		auto &project = app.project();
		auto &view = app.processor->viewState();
		GrmMonolithPluginEditor editor(*app.processor);
		const auto home = [&editor] { return named<HomePanel>(editor, "Home"); };
		if (!held(home() == nullptr, __LINE__))
			return 1;
		frames(editor);
		if (!held(home() != nullptr, __LINE__)) // offered at start
			return 1;
		if (!held(press(*home(), "Sync"), __LINE__))
			return 1;
		auto *commands = named<juce::Button>(*home(), "Send transport");
		if (!held(commands && commands->getToggleState(), __LINE__))
			return 1;
		commands->setToggleState(false, juce::sendNotificationSync);
		if (!held(!app.processor->standalone()->sync.transport() && press(*home(), "Rescan"), __LINE__))
			return 1;
		for (const auto *topic : {"Projects", "Demos", "Audio", "MIDI", "Sync", "Folders", "Display"})
			if (!held(press(*home(), topic), __LINE__))
				return 1;
		editor.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
		frames(editor);
		auto *display = !home() && press(editor, "Home") && home() ? named<HomeTab>(*home(), "Display") : nullptr;
		if (!held(display && display->getToggleState(), __LINE__))
			return 1;
		if (!held(press(*home(), "Projects") && named<juce::Button>(*home(), "Hand drums") != nullptr, __LINE__))
			return 1;
		auto *atStart = named<AnalogSwitch>(*home(), "Show at start");
		if (atStart == nullptr)
			return missing(__LINE__);
		atStart->triggerClick();
		flushChanges();
		if (!held(!app.processor->standalone()->showsHome(), __LINE__))
			return 1;

		// A start is chosen: the desk is that of the new project.
		view.view.store(static_cast<int>(MainView::Room));
		press(*home(), "Hand drums");
		frames(editor);
		if (!held(home() == nullptr && view.shown() == MainView::Overview && app.read("m2_geom") == static_cast<float>(instrument::GEOM_MEMBRANE), __LINE__))
			return 1;

		// A song: its instruments, its phrases, and it plays once its sounds are solved. Taken again, it is as it was.
		auto &data = app.processor->getSequencerData();
		const auto takeSong = [&]
		{
			if (home() == nullptr)
				press(editor, "Home");
			return press(*home(), "Demos") && evenDemos(*home()) && press(*home(), "Drone and sticks");
		};
		if (!held(takeSong(), __LINE__))
			return 1;
		frames(editor);
		if (!held(home() == nullptr && !project.hasFile() && !project.isModified() && data.phrases.enabled({0, 0}) && data.phrases.get({0, 0})->drone && app.read("m1_geom") == static_cast<float>(instrument::GEOM_CLOSED_TUBE), __LINE__))
			return 1;
		const auto wait = [](int times)
		{
			for (int i = 0; i < times; ++i)
			{
				juce::Thread::sleep(20);
				juce::Timer::callPendingTimersSynchronously();
			}
		};
		wait(100);
		if (!held(data.isPlaying.load(), __LINE__))
			return 1;
		data.isPlaying.store(false);
		const auto written = data.phrases.edit({0, 0});
		set(app.state(), "m1_size", 0.4f);
		data.phrases.set({0, 0}, {});
		flushChanges();
		if (!held(takeSong() && question(editor) != nullptr && answer(editor, "Don't save"), __LINE__)) // the work is not lost without a word
			return 1;
		frames(editor);
		if (!held(home() == nullptr && data.phrases.edit({0, 0}) == written && std::abs(app.read("m1_size") - 1.3f) < 1e-3f, __LINE__))
			return 1;
		wait(100);
		data.isPlaying.store(false);
		// To listen is not to change: the next start does not ask.
		if (!held(press(editor, "Home") && press(*home(), "Projects") && press(*home(), "Hand drums"), __LINE__))
			return 1;
		frames(editor);
		if (!held(home() == nullptr && question(editor) == nullptr && !data.phrases.enabled({0, 0}), __LINE__))
			return 1;

		// Ctrl+S writes the project; leaving it changed asks.
		const auto file = folder.getChildFile("Drums.grmproject");
		project.saveAs(file);
		set(app.state(), "m1_hardness", 0.9f);
		flushChanges();
		if (!held(project.isModified() && editor.keyPressed(juce::KeyPress('s', juce::ModifierKeys::commandModifier, 0)) && !project.isModified(), __LINE__))
			return 1;
		const auto dialog = [&editor] { return findVisible<Modal>(editor, [](const Modal &m) { return !m.isDismissed(); }); };
		bool closed = false;
		editor.requestStandaloneClose([&closed] { closed = true; });
		if (!held(closed && dialog() == nullptr, __LINE__))
			return 1;
		closed = false;
		set(app.state(), "m1_hardness", 0.2f);
		flushChanges();
		editor.requestStandaloneClose([&closed] { closed = true; });
		if (!held(!closed && dialog() != nullptr, __LINE__))
			return 1;
		button(*dialog(), "Cancel")->onClick();
		frames(editor);
		if (!held(!closed && project.isModified(), __LINE__))
			return 1;
		editor.requestStandaloneClose([&closed] { closed = true; });
		button(*dialog(), "Don't save")->onClick();
		frames(editor);
		if (!held(closed && std::abs(app.read("m1_hardness") - 0.9f) < 1e-6f && !project.isModified(), __LINE__)) // back to its file
			return 1;

		// From the rail; a recent project is one click away.
		project.start(instrument::ProjectStarts::all().front());
		if (!held(press(editor, "Home") && home() != nullptr, __LINE__))
			return 1;
		auto *line = findVisible<RecentLine>(*home(), [](const RecentLine &l) { return l.getName() == "Drums"; });
		if (line == nullptr)
			return missing(__LINE__);
		line->onClick();
		frames(editor);
		if (!held(home() == nullptr && project.name() == "Drums" && app.read("m2_geom") == static_cast<float>(instrument::GEOM_MEMBRANE), __LINE__))
			return 1;

		// Escape closes it, and the keys do not reach the window behind.
		press(editor, "Home");
		if (!held(editor.keyPressed(juce::KeyPress(juce::KeyPress::spaceKey)) && !app.processor->getSequencerData().isPlaying.load(), __LINE__))
			return 1;
		editor.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
		frames(editor);
		return held(home() == nullptr, __LINE__) ? 0 : 1;
	}

	// The application starts over a session that was never saved: the home says so, and leaving it asks.
	int unsavedSession(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		app.project().start(instrument::ProjectStarts::all()[1]);
		set(app.state(), "m1_hardness", 0.61f);
		flushChanges();
		for (const bool empty : {false, true})
		{
			GrmMonolithPluginEditor editor(*app.processor);
			openAside(editor);
			frames(editor);
			const auto home = [&editor] { return named<HomePanel>(editor, "Home"); };
			const auto dialog = [&editor] { return findVisible<Modal>(editor, [](const Modal &m) { return !m.isDismissed(); }); };
			if (!held(home() != nullptr && named<juce::Button>(*home(), "Resume unsaved session") != nullptr, __LINE__))
				return 1;
			editor.keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
			if (!held(dialog() != nullptr, __LINE__))
				return 1;
			button(*dialog(), "Go back")->onClick();
			frames(editor);
			if (!held(home() != nullptr && dialog() == nullptr, __LINE__))
				return 1;
			button(*home(), "Close")->onClick();
			if (!empty)
			{
				button(*dialog(), "Resume")->onClick();
				frames(editor);
				if (!held(home() == nullptr && std::abs(app.read("m1_hardness") - 0.61f) < 1e-6f && app.project().isModified(), __LINE__))
					return 1;
				if (!held(press(editor, "m2_fold_card"), __LINE__))
					return 1;
				// Opened by a hand, it lies over what one was doing: it closes without a word.
				press(editor, "Home");
				if (!held(home() != nullptr && named<juce::Button>(*home(), "Resume unsaved session") == nullptr, __LINE__))
					return 1;
				button(*home(), "Close")->onClick();
				frames(editor);
				if (!held(home() == nullptr && dialog() == nullptr, __LINE__))
					return 1;
				continue;
			}
			button(*dialog(), "Start empty")->onClick();
			if (!held(dialog() != nullptr && std::abs(app.read("m1_hardness") - 0.61f) < 1e-6f, __LINE__)) // nothing is lost without a word
				return 1;
			button(*dialog(), "Don't save")->onClick();
			frames(editor);
			if (!held(home() == nullptr && !app.project().isModified(), __LINE__))
				return 1;
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
			{
				auto *card = named<ModuleCard>(editor, juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "card");
				if (!held(card && card->getPower().getToggleState() == (m == 0), __LINE__))
					return 1;
			}
			grmtest::VirtualKeyboard keys(*app.processor);
			keys.settle();
			keys.listen();
			keys.tap(60);
			if (!held(keys.level(0.0, 0.1) > -90.0, __LINE__))
				return 1;
		}
		return 0;
	}

	// Each module chooses its controllers and its channel, on its own page or in the home; what the DAW sends is told apart by the channel.
	int controllers(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		GrmMonolithPluginEditor editor(*app.processor);
		frames(editor);
		if (auto *home = named<HomePanel>(editor, "Home"))
			home->onClose();
		frames(editor);
		auto &routes = app.processor->midiRoutes();
		app.processor->viewState().focusOf(0).topic.store(static_cast<int>(instrument::FocusTopic::Keys));
		showView(*app.processor, editor, MainView::Focus);
		auto *menu = named<ControllerMenu>(editor, "m1_controllers");
		if (menu == nullptr)
			return missing(__LINE__);
		const auto listed = [&menu](const juce::String &text)
		{
			const auto choices = menu->choices(); // the iterator only borrows it
			for (juce::PopupMenu::MenuItemIterator line(choices); line.next();)
				if (line.getItem().text.contains(text))
					return true;
			return false;
		};
		if (!held(menu->getPill().getChoice() == "Every controller" && routes.devicesOf(0).isEmpty(), __LINE__))
			return 1;
		app.project().saveAs(folder.getChildFile("Routes.grmproject"));
		routes.choose(0, {instrument::MidiDevice{"away-1", "Travel keys"}});
		frames(editor);
		if (!held(menu->getPill().getChoice() == "Travel keys", __LINE__) || !held(listed("Travel keys (not plugged in)"), __LINE__) || !held(app.project().isModified(), __LINE__))
		{
			std::printf("  %s\n", menu->getPill().getChoice().toRawUTF8());
			return 1;
		}
		juce::MemoryBlock state;
		app.processor->getStateInformation(state);
		menu->toggle("away-1");
		if (!held(menu->getPill().getChoice() == "Every controller" && routes.devicesOf(0).isEmpty(), __LINE__))
			return 1;
		app.processor->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
		if (!held(routes.devicesOf(0).size() == 1 && routes.devicesOf(0)[0].name == "Travel keys", __LINE__))
			return 1;
		menu->toggle({});

		press(editor, "Home");
		auto *home = named<HomePanel>(editor, "Home");
		if (home == nullptr)
			return missing(__LINE__);
		home->show("MIDI");
		frames(editor);
		for (const char *name : {"m1_controllers", "m2_controllers", "m3_controllers", "m4_controllers"})
			if (!held(named<ControllerMenu>(*home, name) != nullptr, __LINE__))
				return 1;
		home->onClose();
		frames(editor);

		// Transport at rest: the pedal holds until it comes up, and a module only hears its channel.
		constexpr int BLOCK = 512;
		auto &processor = *app.processor;
		processor.setPlayConfigDetails(0, 2, 48000.0, BLOCK);
		processor.prepareToPlay(48000.0, BLOCK);
		juce::AudioBuffer<float> audio(processor.getTotalNumOutputChannels(), BLOCK);
		const auto run = [&](int blocks, const std::vector<juce::MidiMessage> &messages = {})
		{
			juce::MidiBuffer midi;
			for (const auto &one : messages)
				midi.addEvent(one, 0);
			double energy = 0.0;
			for (int b = 0; b < blocks; ++b, midi.clear())
			{
				processor.processBlock(audio, midi);
				energy += std::pow(audio.getRMSLevel(0, 0, BLOCK), 2.0);
			}
			return energy;
		};
		const auto solve = [&]
		{
			flushChanges();
			for (int i = 0; i < 40; ++i)
			{
				run(1);
				juce::Thread::sleep(15);
			}
		};
		for (const char *other : {"m2_geom", "m3_geom", "m4_geom"})
			set(app.state(), other, 0.0f);
		set(app.state(), "m1_geom", static_cast<float>(instrument::GEOM_STRING));
		set(app.state(), instrument::ROOM_ON_ID, 0.0f);
		solve();
		const auto after = [&](bool pedal, int channel) // what is left of a note once its key is up
		{
			run(30, {juce::MidiMessage::controllerEvent(channel, 64, pedal ? 127 : 0), juce::MidiMessage::noteOn(channel, 60, 0.9f)});
			run(40, {juce::MidiMessage::noteOff(channel, 60)});
			const double left = run(20);
			run(300, {juce::MidiMessage::controllerEvent(channel, 64, 0)});
			return left;
		};
		const double dry = after(false, 1), held1 = after(true, 1);
		std::printf("  after the key: %.3g without the pedal, %.3g with it\n", dry, held1);
		if (!held(held1 > 10.0 * dry && held1 > 0.0, __LINE__))
			return 1;
		set(app.state(), "m1_midi_channel", 2.0f);
		solve();
		const double other = after(true, 1), same = after(true, 2);
		std::printf("  on another channel: %.3g, on its own: %.3g\n", other, same);
		return held(same > 1e6 * other && same > 0.0, __LINE__) ? 0 : 1;
	}

	// The DAW has the project and the devices: the home offers the rest.
	int inHost(const juce::File &folder)
	{
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		GrmMonolithPluginEditor editor(*processor);
		frames(editor);
		if (!held(named<HomePanel>(editor, "Home") == nullptr && named<juce::Button>(editor, "Save project") == nullptr && press(editor, "Home"), __LINE__))
			return 1;
		auto *home = named<HomePanel>(editor, "Home");
		return held(home != nullptr && named<juce::Button>(*home, "MIDI") != nullptr && named<juce::Button>(*home, "Display") != nullptr && named<juce::Button>(*home, "Projects") == nullptr &&
						named<juce::Button>(*home, "Audio") == nullptr && named<juce::Button>(*home, "Sync") == nullptr && named<juce::Button>(editor, "Link") == nullptr &&
						named<juce::Button>(*home, "Show at start") == nullptr, __LINE__) &&
					   // A song asks before it takes the place of what is there, and the DAW starts it.
					   held(press(*home, "Demos") && press(*home, "An dro") && !processor->getSequencerData().phrases.enabled({0, 0}) && answer(editor, "Load"), __LINE__) &&
					   held(processor->getSequencerData().phrases.enabled({0, 0}) && !processor->getSequencerData().isPlaying.load(), __LINE__) ? 0 : 1;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
#if JUCE_WINDOWS
	// Enumerate drivers without taking ownership of the audio interface.
	juce::AudioDeviceManager devices;
	auto &types = devices.getAvailableDeviceTypes();
	const auto asio = std::find_if(types.begin(), types.end(), [](auto *type) { return type->getTypeName() == "ASIO"; });
	if (asio == types.end() || (*asio)->hasSeparateInputsAndOutputs())
		return 1;
	(*asio)->scanForDevices();
	std::printf("ASIO drivers: %s\n", (*asio)->getDeviceNames(false).joinIntoString(", ").toRawUTF8());
#endif
	const auto folder = juce::File::createTempFile("grm-home");
	folder.createDirectory();
	const int failed = sendsClock() + lastSongMidi(folder) + checksInputGate(folder) + monitorsProject(folder) + keepsEverything(folder) + window(folder) + unsavedSession(folder) + controllers(folder) + inHost(folder);
	folder.deleteRecursively();
	std::printf(failed == 0 ? "ALL HOME CHECKS PASSED\n" : "FAIL: %d of the home checks\n", failed);
	return failed;
}
