// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/EditorHarness.hpp"
#include "core/ModuleSounds.h"
#include "core/ParameterRegistry.h"
#include "core/ProjectManager.h"
#include "widgets/home/HomePanel.h"
#include "widgets/home/RecentLine.h"

// The home of the instrument: a project keeps everything and comes back as it was, and nothing is lost without a word.
namespace
{
	using namespace grmtest::editor;
	using instrument::MainView;

	struct Application
	{
		explicit Application(const juce::File &presets, juce::PropertySet &kept) : settings(kept)
		{
			juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
			processor = std::make_unique<GrmMonolithAudioProcessor>(presets);
			processor->runAlone(devices, settings);
		}
		instrument::ProjectManager &project() { return processor->standalone()->project; }
		juce::AudioProcessorValueTreeState &state() { return processor->getAPVTS(); }
		float read(const char *id) { return state().getRawParameterValue(id)->load(); }

		juce::PropertySet &settings;
		juce::AudioDeviceManager devices;
		std::unique_ptr<GrmMonolithAudioProcessor> processor;
	};

	// To the rounding of a knob's travel.
	bool alike(const instrument::ModuleSound &a, const instrument::ModuleSound &b)
	{
		return a.values.size() == b.values.size() && std::all_of(a.values.begin(), a.values.end(), [&b](const auto &value)
		{
			return std::abs(value.second - b.values.at(value.first)) <= 1e-5f * std::max(1.0f, std::abs(value.second));
		});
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

		// Every start is what it says, on a clean desk; what the controllers have learned stays.
		for (const auto &start : instrument::ProjectStarts::all())
		{
			project.start(start);
			flushChanges();
			app.processor->syncPatternSound();
			for (int m = 0; m < instrument::NUM_MODULES; ++m)
			{
				const auto &from = start.instruments[static_cast<std::size_t>(m)];
				const auto prefix = instrument::ParameterRegistry::modulePrefix(m);
				const auto sound = from.preset != nullptr ? instrument::ModuleSounds::ofPreset(from.preset, from.module) : std::nullopt;
				if (!held((from.preset != nullptr) == sound.has_value(), __LINE__))
					return 1;
				const float body = app.read((prefix + "geom").c_str());
				if (!held(sound ? body > 0.0f && alike(*sound, instrument::ModuleSounds::capture(app.state(), m)) : body == 0.0f, __LINE__))
				{
					std::printf("  %s, module %d\n", start.name, m + 1);
					return 1;
				}
			}
			if (!held(!project.isModified() && !project.hasFile() && !data.steps(1)[3].gate.load() && app.read(instrument::SEQ_MIDI_MODE_ID) == 0.0f &&
						  app.processor->getMidiLearnManager().getMappedCC(5) == 21 && view.shown() == MainView::Overview && view.look.skin.load() == 0 && !app.processor->getPresetManager().isDirty(), __LINE__))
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
		app.processor->syncPatternSound();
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
		app.processor->getStateInformation(state);
		{
			juce::PropertySet copy(settings);
			Application again(folder, copy);
			again.processor->setStateInformation(state.getData(), static_cast<int>(state.getSize()));
			again.processor->runAlone(again.devices, copy);
			if (!held(again.project().name() == "Cave session" && again.project().isModified(), __LINE__))
				return 1;
			set(again.state(), "m1_hardness", 0.75f);
			if (!held(!again.project().isModified(), __LINE__))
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
		for (const auto *topic : {"Projects", "Audio", "MIDI", "Folders", "Display"})
			if (!held(press(*home(), topic), __LINE__))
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
						named<juce::Button>(*home, "Audio") == nullptr && named<juce::Button>(*home, "Show at start") == nullptr, __LINE__) ? 0 : 1;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-home");
	folder.createDirectory();
	const int failed = keepsEverything(folder) + window(folder) + inHost(folder);
	folder.deleteRecursively();
	std::printf(failed == 0 ? "ALL HOME CHECKS PASSED\n" : "FAIL: %d of the home checks\n", failed);
	return failed;
}
