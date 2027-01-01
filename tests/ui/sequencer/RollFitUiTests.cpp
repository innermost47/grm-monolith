// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A track has its roll from the start (ROLL-FIT): it offers them until one is chosen, a sound brings its own, and nothing that is written
// changes on the way.
#include "support/stage/EditorHarness.hpp"
#include "core/modules/PlayerSounds.h"
#include "core/projects/PresetManager.h"
#include "core/rolls/SoundRolls.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringSet.hpp"
#include "widgets/modules/ModuleShelf.h"
#include "core/sequencer/tracks/OpenTracks.h"
#include "widgets/modules/ModulePowerSwitch.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/sequencer/tracks/TrackLine.h"
#include "widgets/sequencer/tracks/TrackOff.h"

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

	struct Studio
	{
		explicit Studio(const juce::File &folder = juce::File::createTempFile("grm-roll-fit")) : processor(std::make_unique<GrmMonolithAudioProcessor>(folder))
		{
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			openAside(*editor);
			editor->setSize(1500, 940);
			showView(*processor, *editor, MainView::Overview);
			for (int m = 1; m <= NUM_MODULES; ++m)
			{
				knob(m, "power", 1.0f);
				knob(m, "geom", GEOM_PLATE);
			}
			module(0);
			unfold(true);
		}
		void unfold(bool all) // every track, or that of the module alone
		{
			OpenTracks(processor->viewState().openTracks, processor->viewState().track, NUM_MODULES).setAll(all);
			if (!all)
				processor->viewState().openTracks.store(OpenTracks::AS_CHOSEN);
			frames(*editor);
		}
		TrackLane *lane(int track) { return named<TrackLane>(*editor, "m" + juce::String(track + 1) + "_track"); }
		void knob(int m, const char *suffix, float value)
		{
			set(processor->getAPVTS(), "m" + juce::String(m) + "_" + suffix, value);
			frames(*editor);
		}
		void module(int which)
		{
			processor->viewState().module.store(which);
			frames(*editor);
		}
		RollPicker *offer(int track = 0) { return lane(track) != nullptr ? named<RollPicker>(*lane(track), "Rolls") : nullptr; }
		juce::Button *card(RollKind kind, int track) { return offer(track) != nullptr ? named<juce::Button>(*offer(track), juce::String("Use ") + rollInfo(kind).name) : nullptr; }
		bool take(RollKind kind, int track = 0)
		{
			auto *one = card(kind, track);
			const bool hit = one != nullptr && one->isShowing() && clickWindow(*one, one->getLocalBounds().toFloat().getCentre(), 1);
			frames(*editor);
			return hit;
		}
		std::vector<RollKind> offered(int track = 0)
		{
			std::vector<RollKind> all;
			for (int k = 0; k < ROLL_KINDS; ++k)
				if (card(static_cast<RollKind>(k), track) != nullptr)
					all.push_back(static_cast<RollKind>(k));
			return all;
		}
		void pattern(int slot, int track = 0)
		{
			auto &row = named<PatternKeys>(*editor, "m" + juce::String(track + 1) + "_patterns")->getRow();
			const auto at = row.slotBounds(slot).getCentre();
			dragMouse(row, at, at);
			frames(*editor);
		}
		void scene(int slot)
		{
			auto &row = *named<SlotRow>(*findVisible<SceneSelector>(*editor, [](const auto &) { return true; }), "Scene keys");
			const auto at = row.slotBounds(slot).getCentre();
			dragMouse(row, at, at);
			frames(*editor);
		}
		bool preset(const juce::String &title)
		{
			auto &presets = processor->getPresetManager();
			for (int i = 0; i < presets.programCount(); ++i)
				if (PresetManager::titleOf(presets.programName(i)) == title)
				{
					processor->edits().choosePreset(i);
					frames(*editor);
					return true;
				}
			return false;
		}
		bool sound(const juce::String &name, int track, bool mine = false)
		{
			ModuleShelf shelf(editor->shared(), track);
			for (const auto &entry : shelf.entries())
				if (entry.name == name && entry.mine == mine && !entry.together)
				{
					const bool taken = shelf.take(entry);
					frames(*editor);
					return taken;
				}
			return false;
		}
		RollKind roll(int track = 0) { return data().rollOf(data().shown(track)); }
		bool chose(int track = 0) { return data().choseRoll(data().shown(track)); }
		void write(int track, std::initializer_list<std::pair<int, int>> notes)
		{
			processor->edits().beginSequence();
			for (const auto &[step, note] : notes)
			{
				auto &one = data().steps(data().shown(track))[static_cast<std::size_t>(step)];
				one.gate.store(true);
				one.note.store(note);
			}
			processor->edits().endSequence();
			frames(*editor);
		}
		std::vector<std::pair<double, int>> notes(int track = 0)
		{
			std::vector<std::pair<double, int>> all;
			const auto id = data().shown(track);
			if (const auto phrase = data().phrases.enabled(id) ? data().phrases.get(id) : nullptr)
				for (const auto &n : phrase->notes)
					all.push_back({n.start, n.note});
			else
				for (int s = 0; s < data().trackGrid(id).count(); ++s)
					if (const auto &one = data().steps(id)[static_cast<std::size_t>(s)]; one.gate.load())
						all.push_back({s * data().trackGrid(id).quarters(), one.note.load()});
			return all;
		}
		bool undo() { const bool done = processor->edits().move(false); frames(*editor); return done; }
		bool redo() { const bool done = processor->edits().move(true); frames(*editor); return done; }
		SequencerData &data() { return processor->getSequencerData(); }

		std::unique_ptr<GrmMonolithAudioProcessor> processor;
		std::unique_ptr<GrmMonolithPluginEditor> editor;
	};
	using Kinds = std::vector<RollKind>;
	const Kinds PLAIN{RollKind::Steps, RollKind::Piano, RollKind::Drone, RollKind::Paint}, WITH_STRINGS{RollKind::Steps, RollKind::Piano, RollKind::Drone, RollKind::Strings, RollKind::Paint};

	void offers()
	{
		Studio d;
		bool all = true;
		for (int t = 0; t < NUM_MODULES; ++t)
			all &= held(d.offered(t) == PLAIN && !d.chose(t), __LINE__);
		preview(*d.editor, "build/claude/cap/rolls-offered.png");
		check(all, "every open track shows the cards of its rolls from the start");

		// Chosen, undone, done again.
		check(d.take(RollKind::Piano) && d.roll() == RollKind::Piano && d.offer() == nullptr && d.offered(1) == PLAIN, "a click chooses, and the row goes");
		check(d.undo() && d.offered() == PLAIN && !d.chose() && d.redo() && d.roll() == RollKind::Piano && d.offer() == nullptr, "undone, it is offered again; done again, it is gone");
		check(d.take(RollKind::Drone, 1) && d.roll(1) == RollKind::Drone && d.offer(1) == nullptr, "on another track as well");
		check(d.take(RollKind::Steps, 2) && d.roll(2) == RollKind::Steps && d.chose(2) && d.offer(2) == nullptr, "steps are a choice too");

		// It is not asked again: another pattern, another scene, a track that is cleared.
		d.pattern(3);
		d.pattern(2, 2);
		bool asked = d.offer() != nullptr || d.offer(2) != nullptr || d.roll() != RollKind::Piano;
		d.scene(5);
		asked |= !held(d.offer() == nullptr && d.offer(2) == nullptr && d.roll() == RollKind::Piano && d.offered(3) == PLAIN, __LINE__);
		d.data().clearPattern(d.data().shown(2));
		frames(*d.editor);
		check(!asked && d.offer(2) == nullptr, "a roll that is chosen stays, from pattern to pattern and from scene to scene");

		// Saved and opened again.
		juce::MemoryBlock saved;
		d.processor->getStateInformation(saved);
		Studio back;
		back.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		frames(*back.editor);
		check(back.offer() == nullptr && back.roll() == RollKind::Piano && back.offer(2) == nullptr && back.offered(3) == PLAIN, "saved and opened again, what is chosen and what is not");
	}

	void neverInTheWay()
	{
		Studio d;
		auto &lane = *d.lane(0);
		clickWindow(lane, {static_cast<float>(d.offer()->getRight()) - 2.0f, 4.0f}, 1);
		frames(*d.editor);
		check(d.notes().empty() && d.offer() != nullptr, "where the cards are, a click writes no step");
		d.unfold(false);
		auto &glance = named<TrackLine>(*d.editor, "m2_line")->getGlance();
		const auto cell = glance.cell(0).getCentre();
		const bool there = clickWindow(glance, cell, 1);
		frames(*d.editor);
		check(there && d.notes(1).size() == 1 && d.roll(1) == RollKind::Steps && d.chose(1), "on a folded track, a click on a step writes it, and that is a choice");
		d.unfold(true);
		check(d.offer(1) == nullptr && d.lane(1)->getLoop().isShowing(), "open, it has its steps");

		d.knob(3, "power", 0.0f);
		const auto asleep = [&](int track) { return named<TrackOff>(*d.editor, "m" + juce::String(track + 1) + "_off"); };
		const bool off = d.offer(2) == nullptr && asleep(2) != nullptr && !d.lane(2)->getLoop().isShowing();
		clickWindow(*d.lane(2), d.lane(2)->strokeAt(3), 1);
		frames(*d.editor);
		check(off && d.notes(2).empty(), "a module that is off has no steps either, to see or to touch: it says that it is off");
		preview(*d.editor, "track-off.png");
		auto *wakes = findVisible<ModulePowerSwitch>(*asleep(2), [](const auto &) { return true; });
		check(wakes != nullptr && clickWindow(*wakes, wakes->getLocalBounds().toFloat().getCentre(), 1), "its switch is there");
		frames(*d.editor);
		check(asleep(2) == nullptr && d.offered(2) == PLAIN && d.undo() && asleep(2) != nullptr && d.redo() && d.offered(2) == PLAIN, "switched on, its cards come; undone, it sleeps again");
		d.write(3, {{2, 50}});
		d.knob(4, "power", 0.0f);
		check(asleep(3) == nullptr && d.lane(3)->getLoop().isShowing(), "what is written on a module that is off stays in sight");
		d.undo();
		d.knob(4, "power", 1.0f);
		d.knob(3, "power", 0.0f);
		d.processor->viewState().track.store(0); // the one that stays open
		d.unfold(false);
		auto *line = named<TrackLine>(*d.editor, "m3_line");
		check(line != nullptr && !line->getGlance().isShowing() && asleep(2) != nullptr, "folded too");
		d.unfold(true);
		d.knob(3, "power", 1.0f);
		check(d.offered(2) == PLAIN, "on again, it offers its rolls");

		d.knob(4, "geom", GEOM_STRING);
		d.knob(4, "exciter", ExciterPluck);
		d.knob(4, "string_set", Tanpura);
		const bool strings = held(d.offered(3) == WITH_STRINGS, __LINE__);
		check(strings && d.take(RollKind::Strings, 3) && d.offer(3) == nullptr && d.undo() && d.offered(3) == WITH_STRINGS, "a tanpura has the roll of its strings, undone in one step");

		bool tidy = true;
		for (const auto &[wide, high] : {std::pair{600, 320}, {1000, 700}, {1900, 1100}})
		{
			d.editor->setSize(wide, high);
			frames(*d.editor);
			if (auto *row = d.offer(2))
				tidy &= held(row->getParentComponent()->getLocalBounds().contains(row->getBounds()) && row->getWidth() > 0, __LINE__);
		}
		check(tidy, "it fits in a window of any size");
	}

	void presets()
	{
		Studio d;
		check(d.preset("Didgeridoo") && d.roll() == RollKind::Drone && d.offer() == nullptr && d.undo() && d.offered() == PLAIN && d.redo() && d.roll() == RollKind::Drone,
			  "a sound brings its roll, and both are undone together");
		check(d.preset("Tabla") && d.roll() == RollKind::Steps && d.chose() && d.roll(1) == RollKind::Steps && d.offer() == nullptr, "a drum brings its steps");
		check(d.preset("Init") && d.roll() == RollKind::Steps, "Init brings none");

		// Over notes.
		Studio w;
		w.write(0, {{0, 60}, {3, 64}, {8, 67}});
		const auto written = w.notes();
		const bool loaded = w.preset("Bansuri");
		const auto asLong = [&] { return w.data().phrases.edit(w.data().shown(0)).length == w.data().trackGrid(0).sceneQuarters(); };
		check(loaded && w.roll() == RollKind::Flute && w.notes() == written && asLong(), "the notes that are written stay, as long, in the roll of the new sound");
		check(w.undo() && w.roll() == RollKind::Steps && w.notes() == written && w.processor->getPresetManager().currentName() != "Factory / Bansuri" && w.redo() && w.roll() == RollKind::Flute && w.notes() == written, "undone and done again with the sound");
		const auto id = w.data().shown(0);
		auto phrase = w.data().phrases.edit(id);
		phrase.notes[1].start += 0.07;
		phrase.notes.push_back(phrase.notes[0]);
		phrase.notes.back().note = 72;
		w.data().phrases.set(id, phrase);
		const auto fine = w.notes();
		check(w.preset("Tabla") && w.roll() == RollKind::Flute && w.notes() == fine, "steps cannot say a chord off the grid: the track keeps its roll, and its notes");
		check(w.preset("Didgeridoo") && w.roll() == RollKind::Drone && w.notes() == fine, "a line can");

		// An instrument alone, on one track.
		Studio one;
		one.take(RollKind::Paint, 2);
		check(one.sound("Didgeridoo", 1) && one.roll(1) == RollKind::Drone && one.offered() == PLAIN && one.roll(2) == RollKind::Paint && one.undo() && one.offered(1) == PLAIN,
			  "the sound of one module brings the roll of its track alone");
		one.take(RollKind::Drone);
		one.knob(1, "geom", GEOM_OPEN_TUBE);
		one.knob(1, "exciter", ExciterBlow);
		check(one.roll() == RollKind::Drone, "another body or another hand never changes the roll");
	}

	void saved()
	{
		const auto folder = juce::File::createTempFile("grm-roll-fit-user");
		{
			Studio d(folder);
			d.take(RollKind::Paint);
			d.take(RollKind::Steps, 1);
			ModuleShelf shelf(d.editor->shared(), 0);
			check(d.processor->getPresetManager().saveUser("Painted") && shelf.save("Painted alone", {}), "a sound is saved with its rolls");
		}
		Studio d(folder);
		check(d.processor->getPresetManager().loadUser("Painted"), "it is there");
		frames(*d.editor);
		check(d.roll() == RollKind::Paint && d.chose(1) && d.roll(1) == RollKind::Steps && d.offered(2) == PLAIN, "and brings them back, those that were chosen");
		check(d.sound("Painted alone", 3, true) && d.roll(3) == RollKind::Paint, "so does that of a module, on any track");

		// An older one says nothing of it.
		auto xml = PresetManager::factorySound("Factory / Didgeridoo");
		SoundRolls::take(*xml);
		check(PresetLibrary(folder).write("Older", *xml), "an older sound");
		Studio old(folder);
		const bool loaded = old.processor->getPresetManager().loadUser("Older");
		frames(*old.editor);
		check(loaded && old.offered() == PLAIN, "leaves the track as it was");
		folder.deleteRecursively();

		// Every one of the factory has one for each module that is played.
		bool all = true;
		for (const auto &name : PresetManager::factoryNames())
		{
			auto sound = PresetManager::factorySound(name);
			const auto rolls = SoundRolls::take(*sound);
			all &= held(rolls[0].has_value(), __LINE__);
		}
		check(all, "every sound of the factory has its roll");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	offers();
	neverInTheWay();
	presets();
	saved();
	std::printf("%d failures\n", failures);
	return failures == 0 ? 0 : 1;
}
