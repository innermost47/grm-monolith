// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The project of the application (PROJECT-SAVE), as the artist lives with it: the star beside its name, Ctrl+S, the question when
// the window closes, and what is found again after the application has fallen.
#include "support/stage/Application.hpp"
#include "support/stage/EditorHarness.hpp"
#include "support/stage/SoundBrowsing.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include <random>
#include "core/modules/ParameterRegistry.h"
#include "widgets/modules/ModulePowerSwitch.h"
#include "widgets/projects/FileQuestion.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/projects/ProjectBar.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/home/HomePanel.h"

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

	const juce::KeyPress CTRL_S('S', juce::ModifierKeys::commandModifier, 0);

	// The application in its window. The home it opens on is closed, unless `welcome`.
	struct Desktop
	{
		Desktop(const juce::File &folder, juce::PropertySet &settings, bool welcome = false) : app(folder, settings)
		{
			app.processor->preferences().setVisited();
			window = std::make_unique<GrmMonolithPluginEditor>(*app.processor);
			openAside(*window);
			window->setSize(1500, 940);
			frames(*window);
			if (!welcome)
				window->closeHome();
			showView(*app.processor, *window, MainView::Overview);
		}

		GrmMonolithPluginEditor &editor() { return *window; }
		ProjectManager &project() { return app.project(); }
		SequencerData &data() { return app.processor->getSequencerData(); }

		// What is written in the bar once it has looked at the project.
		juce::String title()
		{
			frames(*window, 70);
			return shownTitle();
		}
		juce::String shownTitle()
		{
			auto *bar = findVisible<ProjectBar>(*window, [](const auto &) { return true; });
			auto *pill = bar != nullptr ? findVisible<MenuPill>(*bar, [](const auto &) { return true; }) : nullptr;
			return pill != nullptr ? pill->getChoice() + (pill->hasStar() ? " *" : "") : juce::String("no bar");
		}
		MenuPill *templates() { return findVisible<MenuPill>(*window, [](const auto &item) { return item.getComponentID() == "presetSelector"; }); }
		TrackLane *openSteps(int track)
		{
			app.processor->viewState().chooseTrack(track);
			frames(*window);
			auto *lane = named<TrackLane>(*window, "m" + juce::String(track + 1) + "_track");
			if (lane == nullptr)
				return nullptr;
			const auto click = [&](juce::Component &control)
			{
				clickWindow(control, control.getLocalBounds().toFloat().getCentre(), 1);
				frames(*window);
			};
			if (auto *power = findVisible<ModulePowerSwitch>(*lane, [](const auto &) { return true; }))
				click(*power);
			if (auto *steps = named<juce::Button>(*lane, "Use Steps"))
				click(*steps);
			return lane;
		}
		void write(int step, int track = 0)
		{
			auto *lane = openSteps(track);
			if (lane == nullptr)
				return check(false, "the requested track is in sight");
			const bool blank = !written(step, track);
			const bool sent = clickWindow(*lane, lane->field(step).getCentre(), 1);
			frames(*window);
			const bool added = blank && sent && written(step, track);
			if (!added)
				std::printf("  track %d, step %d, blank %d, click sent %d\n", track + 1, step + 1, blank, sent);
			check(added, "the click writes a new step on the requested track");
		}
		bool written(int step, int track = 0) { return std::as_const(data()).steps({0, track, 0})[static_cast<std::size_t>(step)].gate.load(); }
		bool undo() { const bool done = app.processor->edits().move(false); frames(*window); return done; }
		// A key goes to who has the keyboard, then up from parent to parent.
		bool save(juce::Component *from = nullptr)
		{
			bool taken = false;
			for (auto *one = from != nullptr ? from : window.get(); one != nullptr && !taken; one = one->getParentComponent())
				taken = one->keyPressed(CTRL_S);
			return taken;
		}
		// The cross of the window: whether it closes at once, and later once it is answered.
		bool leave() { closed = false; window->requestStandaloneClose([this] { closed = true; }); return closed; }
		Modal *asked() { return findVisible<Modal>(*window, [](const Modal &m) { return !m.isDismissed(); }); }

		Application app;
		std::unique_ptr<GrmMonolithPluginEditor> window;
		bool closed = false;
	};

	// The hand that says where a project goes: `where`, or none when it is refused.
	struct Hand
	{
		Hand() { FileQuestion::answer = [this](FileQuestion::For, const juce::File &) { ++times; return where; }; }
		~Hand() { FileQuestion::answer = nullptr; }
		juce::File where;
		int times = 0;
	};

	void star(const juce::File &folder)
	{
		juce::PropertySet settings;
		Desktop d(folder, settings);
		auto &data = d.data();
		check(d.title() == "Untitled", "the first start: a project without a name, and no star");
		d.openSteps(0);
		check(data.choseRoll({0, 0, 0}) && !d.written(4) && d.title() == "Untitled *", "choosing Steps is an edit of its own");
		d.write(4);
		check(d.written(4) && d.title() == "Untitled *", "one more note: the star is beside the name of the project");
		check(!d.templates()->hasStar(), "never beside the template");
		check(d.undo() && !d.written(4) && data.choseRoll({0, 0, 0}) && d.title() == "Untitled *", "undoing the note leaves the choice of Steps");
		check(d.undo() && !data.choseRoll({0, 0, 0}) && d.title() == "Untitled", "undoing that choice leaves nothing to save");
		check(d.app.processor->edits().move(true) && data.choseRoll({0, 0, 0}) && d.title() == "Untitled *", "redo brings back Steps and the star");
		check(d.app.processor->edits().move(true) && d.written(4) && d.title() == "Untitled *", "the next redo brings back the note");
		check(d.undo() && d.undo() && !d.written(4) && d.title() == "Untitled", "both undone again, the project is clean");

		for (const auto view : {MainView::Focus, MainView::Gestures, MainView::Room, MainView::Look, MainView::Overview})
			showView(*d.app.processor, d.editor(), view, 2);
		check(d.title() == "Untitled", "to look at every page changes nothing");
		d.write(4);
		Hand hand;
		hand.where = folder.getChildFile("Looks.grmproject");
		check(d.save() && d.title() == "Looks", "saved");
		d.write(5);
		check(d.title() == "Looks *" && d.undo() && !d.written(5) && d.written(4) && d.title() == "Looks", "undoing the only new note clears the star");
		data.selectScene(3);
		frames(d.editor(), 5);
		juce::Thread::sleep(100);
		flushChanges();
		check(d.title() == "Looks", "nor to look at another scene");
		if (auto *keys = named<PatternKeys>(d.editor(), "m1_patterns"))
		{
			const auto at = keys->getRow().slotBounds(2).getCentre();
			dragMouse(keys->getRow(), at, at);
		}
		check(data.chosen(3, 0).pattern == 2 && d.title() == "Looks", "nor at a blank pattern in it");
		data.selectScene(0);
		frames(d.editor());
		data.liveMode.store(true);
		if (auto *click = named<IconButton>(d.editor(), "Metronome"))
			click->setToggleState(true, juce::sendNotificationSync);
		check(data.metronome.load() && d.title() == "Looks", "nor Live, nor the metronome");
		{
			VirtualKeyboard keys(*d.app.processor);
			keys.settle(300);
			data.isPlaying.store(true);
			for (int i = 0; i < 30; ++i)
			{
				keys.wait(0.1);
				frames(d.editor(), 2);
			}
			keys.tap(60);
			check(d.title() == "Looks", "nor to play it, with a hand on the keys");
			data.isPlaying.store(false);
		}

		// Every knob turned by a hand, then given back one by one by the undo.
		std::mt19937 random(7);
		std::uniform_real_distribution<float> anywhere(0.0f, 1.0f);
		int turned = 0;
		for (const auto &def : ParameterRegistry::definitions())
		{
			auto *knob = d.app.state().getParameter(def.id);
			if (def.session || turned >= EDIT_HISTORY_LIMIT - 1)
				continue;
			const auto turn = [&](float to)
			{
				knob->beginChangeGesture();
				knob->setValueNotifyingHost(to);
				knob->endChangeGesture();
			};
			turn(anywhere(random));
			++turned;
		}
		const bool changed = d.project().isModified();
		while (d.app.processor->edits().move(false) && d.project().isModified())
			;
		check(changed && !d.project().isModified() && d.title() == "Looks", "knobs turned, then given back by the undo: nothing to save");

		// By its value: turned away, and back to the same place by the hand itself.
		set(d.app.state(), "m1_hardness", 0.1234f);
		const bool away = d.project().isModified();
		d.save();
		const float there = d.app.read("m1_hardness");
		set(d.app.state(), "m1_hardness", 0.9f);
		set(d.app.state(), "m1_hardness", there);
		check(away && !d.project().isModified(), "a knob put back exactly where it was changes nothing");
	}

	void templates(const juce::File &folder)
	{
		juce::PropertySet settings;
		Desktop d(folder, settings);
		Hand hand;
		hand.where = folder.getChildFile("Raga.grmproject");
		auto &presets = d.app.processor->getPresetManager();
		check(presets.saveUser("Mine"), "a template of the artist");
		const auto file = folder.getChildFile("Mine.grmpreset");
		const auto before = file.loadFileAsString();
		d.write(2);
		d.save();
		check(takeSound(d.editor(), d.templates(), "Sitar") && d.written(2) && d.title() == "Raga *" && d.templates()->getChoice() == "Sitar", "a template changes the sound, the notes stay, and it is the project that has changed");
		check(d.undo() && d.title() == "Raga" && d.written(2), "one undo gives back the sound");
		check(takeSound(d.editor(), d.templates(), "Mine"), "taken from the browser");
		set(d.app.state(), "m1_hardness", 0.13f);
		check(d.title() == "Raga *" && d.templates()->getChoice() == "Mine", "a knob turned since is the project's");
		d.save();
		check(before.isNotEmpty() && file.loadFileAsString() == before && d.title() == "Raga", "Ctrl+S writes the project, the template is as it was");
		auto *browser = openBrowser(d.editor(), d.templates());
		check(browser != nullptr && button(*browser, "Save as a template...") != nullptr, "to make a template of it is a gesture of its own, in their window");
		if (browser != nullptr)
			browser->onDone();
		d.write(5);
	}

	// Each pattern with its instrument (PATTERN-SOUNDS): choosing one changes the project, to look at another does not.
	void instruments(const juce::File &folder)
	{
		juce::PropertySet settings;
		Desktop d(folder, settings);
		Hand hand;
		hand.where = folder.getChildFile("Two.grmproject");
		const auto look = [&](int pattern) { d.data().choose({0, 0, pattern}); d.app.processor->syncSceneSound(); frames(d.editor()); };
		const auto body = [&](const juce::String &sound) { return takeSound(d.editor(), named<juce::Button>(d.editor(), "m1_sounds"), sound); };
		check(body("Sitar"), "a sitar");
		d.write(2, 1); // on another track: where notes are written, which pattern plays is the project's too
		d.save();
		check(d.title() == "Two", "saved");
		look(1);
		check(d.title() == "Two", "a blank pattern is looked at: nothing has changed");
		check(body("Bansuri") && d.title() == "Two *", "a flute is chosen for it: that is the project's");
		d.save();
		const float flute = d.app.read("m1_geom");
		look(0);
		check(d.title() == "Two" && d.app.read("m1_geom") != flute, "saved, and the first one looked at: nothing has changed");
		look(4);
		look(1);
		look(3);
		check(d.title() == "Two", "nor by going from one to the other");
		look(1);
		auto *knob = d.app.state().getParameter("m1_hardness");
		const auto turn = [&](float to) { knob->beginChangeGesture(); knob->setValueNotifyingHost(to); knob->endChangeGesture(); };
		const float was = knob->getValue();
		turn(was < 0.5f ? 0.9f : 0.1f);
		look(0);
		check(d.title() == "Two *", "a knob turned on the flute is seen from the first one");
		check(d.undo() && d.title() == "Two" && d.app.read("m1_geom") == flute, "undone, there is nothing to save");
		look(0);
		juce::MemoryBlock session;
		d.app.processor->getStateInformation(session);
		settings.setValue("filterState", session.toBase64Encoding());
		Desktop again(folder, settings);
		check(again.app.read("m1_geom") != flute && again.data().sounds.instrumentOf({0, 0, 1}) != again.data().sounds.instrumentOf({0, 0, 0}), "the application started again: the sitar in sight");
		again.data().choose({0, 0, 1});
		again.app.processor->syncSceneSound();
		check(again.app.read("m1_geom") == flute, "and the flute on its pattern");
	}

	void shortcut(const juce::File &folder)
	{
		juce::PropertySet settings;
		Desktop d(folder, settings);
		Hand hand;
		d.write(1);
		check(d.save() && hand.times == 1 && !d.project().hasFile() && d.title() == "Untitled *", "Ctrl+S asks where the first time; refused, nothing is lost and the star stays");
		hand.where = folder.getChildFile("Songs/First.grmproject");
		check(d.save() && hand.where.existsAsFile() && d.project().name() == "First", "given a place, it is written there");
		frames(d.editor(), 1);
		check(!d.project().isModified() && d.shownTitle() == "First", "the star leaves at once");
		d.write(3);
		check(d.title() == "First *" && d.save() && hand.times == 2 && d.title() == "First", "after that, it does not ask");

		// Whoever has the keyboard.
		d.write(6);
		auto *browser = openBrowser(d.editor(), d.templates());
		auto *field = browser != nullptr ? findVisible<juce::TextEditor>(*browser, [](const auto &) { return true; }) : nullptr;
		if (field != nullptr)
			field->setText("sit");
		check(field != nullptr && d.save(field) && !d.project().isModified() && field->getText() == "sit", "from a field where the artist types, it saves too");
		if (browser != nullptr)
			browser->onDone();
		frames(d.editor());
		d.write(7);
		if (auto *home = (press(d.editor(), "Home"), frames(d.editor()), named<HomePanel>(d.editor(), "Home")))
			check(d.save(home) && !d.project().isModified(), "and from the home");
		else
			check(false, "the home opens");
		d.editor().closeHome();
		frames(d.editor());
		d.write(8);
		d.leave();
		check(d.asked() != nullptr && d.save(d.asked()) && d.project().isModified() && d.asked() != nullptr, "a question that is open is answered first");
		answer(d.editor(), "Cancel");

		// It cannot be written.
		const auto file = d.project().file();
		const auto held = file.loadFileAsString();
		file.setReadOnly(true);
		d.save();
		check(d.asked() != nullptr && d.project().isModified() && file.loadFileAsString() == held && d.written(8), "a protected file: it is said, and nothing is lost, there nor here");
		answer(d.editor(), "OK");
		d.leave();
		answer(d.editor(), "Save");
		check(!d.closed && d.asked() != nullptr, "nor does the window close on it");
		answer(d.editor(), "OK");
		file.setReadOnly(false);
		check(d.save() && !d.project().isModified(), "freed, it is written");
		d.write(9);
		file.getParentDirectory().deleteRecursively();
		check(d.save() && file.existsAsFile() && !d.project().isModified(), "its folder is gone: it is made again");
	}

	void closing(const juce::File &folder)
	{
		for (const bool named : {false, true})
		{
			juce::PropertySet settings;
			const auto file = folder.getChildFile(named ? "Close.grmproject" : "Later.grmproject");
			{
				Desktop d(folder, settings);
				Hand hand;
				hand.where = file;
				if (named)
				{
					d.write(0);
					d.save();
				}
				std::printf("  %s\n", named ? "a project with its file" : "a project that has none yet");
				check(d.leave() && d.asked() == nullptr, "nothing has changed: it closes without a word");
				d.write(4);
				check(!d.leave() && d.asked() != nullptr && button(*d.asked(), "Save") && button(*d.asked(), "Don't save") && button(*d.asked(), "Cancel"), "a change: Save, Don't save or Cancel");
				answer(d.editor(), "Cancel");
				check(!d.closed && d.written(4) && d.project().isModified(), "Cancel: all is as it was");
				if (!named)
				{
					hand.where = juce::File();
					d.leave();
					answer(d.editor(), "Save");
					check(!d.closed && d.written(4) && d.project().isModified(), "Save, then no place given: the window stays");
				}
				d.leave();
				answer(d.editor(), "Don't save");
				check(d.closed && !d.project().isModified(), "Don't save: it closes");
			}
			{
				Desktop d(folder, settings);
				check(!d.written(4) && d.written(0) == named && !d.project().isModified() && d.project().name() == (named ? "Close" : "Untitled"), "started again, what was refused does not come back");
				Hand hand;
				hand.where = file;
				d.write(5);
				d.leave();
				answer(d.editor(), "Save");
				check(d.closed && file.existsAsFile(), "Save: written, then closed");
			}
			Desktop d(folder, settings);
			check(d.written(5) && !d.project().isModified() && d.project().file() == file, "started again, it is there, and saved");

			// Changed, kept by the clock, then undone: the last word is the one that counts.
			d.write(6);
			d.project().keep();
			d.undo();
			check(d.leave() && !Desktop(folder, settings).project().isModified(), "a change taken back before leaving is not told the next time");
		}
	}

	juce::PropertiesFile::Options kept(const juce::File &folder)
	{
		juce::PropertiesFile::Options options;
		options.applicationName = "app";
		options.filenameSuffix = ".settings";
		options.folderName = folder.getFullPathName();
		return options;
	}

	// The application falls: nothing is asked, nothing is told. What is on the disk is all there is.
	void fall(const juce::File &folder)
	{
		const auto disk = folder.getChildFile("app.settings"), first = folder.getChildFile("First day.grmproject"), second = folder.getChildFile("Second day.grmproject");
		const auto options = kept(folder);
		constexpr int DRUM = 2; // Four bodies opens with a drone on the first track and steps on the third.
		juce::MemoryBlock left;
		{
			juce::PropertiesFile settings(disk, options);
			Desktop d(folder, settings);
			Hand hand;
			hand.where = first;
			d.write(1);
			d.save();
			d.project().start(ProjectStarts::all()[1]);
			frames(d.editor());
			hand.where = second;
			d.write(2, DRUM);
			d.save();
			disk.loadFileAsData(left); // it falls here
		}
		disk.replaceWithData(left.getData(), left.getSize());
		{
			juce::PropertiesFile settings(disk, options);
			Desktop d(folder, settings);
			check(d.project().file() == second && d.written(2, DRUM) && !d.written(1) && !d.project().isModified(), "fallen after a save: that project comes back, under its own name");
			d.write(3, DRUM);
			std::printf("  waits for the clock that keeps the session\n");
			for (const auto end = juce::Time::getMillisecondCounter() + 21500; juce::Time::getMillisecondCounter() < end; juce::Thread::sleep(20))
				flushChanges();
			left.reset();
			disk.loadFileAsData(left); // and here, with a note that was never saved
		}
		disk.replaceWithData(left.getData(), left.getSize());
		juce::PropertiesFile settings(disk, options);
		Desktop d(folder, settings, true);
		auto *home = named<HomePanel>(d.editor(), "Home");
		check(d.written(3, DRUM) && d.project().isModified() && home != nullptr && button(*home, "Resume unsaved session") != nullptr, "fallen with a note that was never saved: it is there, and the home says so");
		check(home != nullptr && press(*home, "Resume unsaved session") && d.title() == "Second day *", "taken up again, it still has its star");
		check(d.save() && d.project().file() == second && second.loadFileAsString() != first.loadFileAsString() && d.title() == "Second day", "Ctrl+S writes it in its own file");
		check(ProjectManager(*d.app.processor, settings).open(second) && d.written(3, DRUM), "with the note");
	}

	// What the settings may hold when the application starts.
	void starts(const juce::File &folder)
	{
		juce::PropertySet settings;
		const auto file = folder.getChildFile("Moved.grmproject"), other = folder.getChildFile("Other.grmproject");
		{
			Desktop d(folder, settings);
			Hand hand;
			hand.where = other;
			d.write(1);
			d.save();
			hand.where = file;
			d.write(2);
			d.project().saveAs(file);
		}
		{
			juce::PropertySet former(settings);
			former.removeValue("projectUnsaved");
			check(!Desktop(folder, former).project().isModified(), "the settings of 0.6.4, a project with its file: nothing to say");
			former.removeValue("projectFile");
			check(Desktop(folder, former).project().isModified(), "the same without a file: it may be work that was never saved");
		}
		{
			juce::PropertySet opened(settings);
			Desktop d(folder, opened);
			d.write(3);
			d.editor().openProject(other);
			check(d.asked() != nullptr && d.project().file() == file && d.written(3), "started with a file while the last session was not saved: it asks first");
			answer(d.editor(), "Cancel");
			check(d.project().file() == file && d.written(3), "refused, the session stays");
			d.editor().openProject(other);
			answer(d.editor(), "Don't save");
			check(d.project().file() == other && !d.written(3) && named<HomePanel>(d.editor(), "Home") == nullptr, "accepted, it is the project of that file");
		}
		file.deleteFile();
		Desktop d(folder, settings);
		check(d.written(2) && !d.project().hasFile() && d.title() == "Untitled *", "its file was moved meanwhile: its work is in the window, and told as not saved");
	}

	void host(const juce::File &folder)
	{
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
		const auto held = std::make_unique<GrmMonolithAudioProcessor>(folder);
		auto &processor = *held;
		juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Undefined);
		GrmMonolithPluginEditor editor(processor);
		frames(editor);
		set(processor.getAPVTS(), "m1_hardness", 0.21f);
		frames(editor, 70);
		auto *pill = findVisible<MenuPill>(editor, [](const auto &item) { return item.getComponentID() == "presetSelector"; });
		check(!editor.keyPressed(CTRL_S) && pill != nullptr && !pill->hasStar(), "inside a DAW, Ctrl+S is the DAW's, and there is no star");
	}

	// Looked at every second on the thread of the window, and kept every twenty: a heavy project must not be felt.
	void cost(const juce::File &folder)
	{
		juce::PropertySet settings;
		Application app(folder, settings);
		auto &data = app.processor->getSequencerData();
		for (int scene = 0; scene < SEQ_SCENES; ++scene)
		{
			for (int t = 0; t < place::SEATED; ++t)
				for (int step = 0; step < 16; step += 2)
					data.steps(PatternId{scene, t, 0})[static_cast<std::size_t>(step)].gate.store(true);
			auto sound = app.processor->currentSound();
			sound.preset = "Scene " + juce::String(scene);
			sound.values[3] = 0.01f * static_cast<float>(scene);
			data.sounds.set(scene, sound);
		}
		const auto time = [](int times, auto what)
		{
			double best = 1e9;
			for (int i = 0; i < times; ++i)
			{
				const auto from = juce::Time::getMillisecondCounterHiRes();
				what();
				best = std::min(best, juce::Time::getMillisecondCounterHiRes() - from);
			}
			return best;
		};
		app.project().keep();
		const double look = time(10, [&] { app.project().isModified(); }), keep = time(3, [&] { app.project().keep(); });
		std::printf("  64 scenes, each with its sound: looked at in %.1f ms, kept in %.1f ms\n", look, keep);
		check(look < 100.0, /* 7 ms at rest: other tests may be running */ "to look whether it has changed is not felt");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI juceRuntime;
	const auto root = juce::File::createTempFile("grm-project-ui");
	const std::pair<const char *, void (*)(const juce::File &)> scenes[] = {
		{"star", star}, {"templates", templates}, {"instruments", instruments}, {"shortcut", shortcut}, {"closing", closing}, {"fall", fall}, {"starts", starts}, {"host", host}, {"cost", cost}};
	for (const auto &[name, play] : scenes)
	{
		std::printf("%s\n", name);
		const auto folder = root.getChildFile(name);
		folder.createDirectory();
		play(folder);
	}
	root.deleteRecursively();
	std::printf("%s\n", failures == 0 ? "ALL PASSED" : "FAILED");
	return failures;
}
