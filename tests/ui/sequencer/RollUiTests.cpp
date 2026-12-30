// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Which roll a track is written in (ROLL-INHERIT): the first click asks, and a blank pattern opens in the roll its track was in. As the
// artist does it, from pattern to pattern and from scene to scene.
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/rolls/RollSwitch.h"
#include "core/strings/StringSetConstants.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/rolls/LanePhrase.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/SequencerDock.h"
#include "widgets/sequencer/tracks/TrackLane.h"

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
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-roll-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		SequencerData &data = processor->getSequencerData();

		Studio()
		{
			openAside(*editor);
			editor->setSize(1500, 940);
			showView(*processor, *editor, MainView::Overview);
			frames(*editor);
		}

		PatternKeys &keys(int track) { return *named<PatternKeys>(*editor, "m" + juce::String(track + 1) + "_patterns"); }
		void click(SlotRow &row, int slot)
		{
			const auto at = row.slotBounds(slot).getCentre();
			dragMouse(row, at, at);
			frames(*editor);
		}
		void pattern(int slot, int track = 0) { click(keys(track).getRow(), slot); }
		void scene(int slot) { click(*named<SlotRow>(*findVisible<SceneSelector>(*editor, [](const auto &) { return true; }), "Scene keys"), slot); }
		void module(int which)
		{
			processor->viewState().module.store(which);
			frames(*editor);
		}
		bool asks() { return named<RollPicker>(*editor, "Rolls") != nullptr; }
		bool opened() { return named<PhraseRoll>(*editor, "Phrase notes") != nullptr && !asks(); }
		bool closed() { return named<PhraseEditor>(*editor, "Phrase editor") == nullptr; }
		void piano(int track = 0)
		{
			press(*editor, "m" + juce::String(track + 1) + "_phrase");
			frames(*editor);
		}
		void close()
		{
			press(*editor, "Close");
			frames(*editor);
		}
		RollKind roll(int track = 0) { return data.rollOf(data.shown(track)); }
		bool blank(int track = 0) { return !data.isEdited(data.shown(track)) && !keys(track).getRow().look(data.shown(track).pattern).used; }
		bool undo() { const bool done = processor->edits().move(false); frames(*editor); return done; }
		bool redo() { const bool done = processor->edits().move(true); frames(*editor); return done; }
	};
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Studio d;
	auto &data = d.data;

	// The first click.
	d.piano();
	check(d.asks() && d.blank() && data.phrases.get({0, 0}) == nullptr, "a click on the piano of a new track asks which roll, and writes nothing");
	if (argc > 1)
		preview(*d.editor, argv[1]);
	d.close();
	check(d.closed() && d.blank() && data.phrases.get({0, 0}) == nullptr && !d.undo(), "closed without an answer, nothing has changed");
	d.piano();
	press(*d.editor, "Roll");
	frames(*d.editor);
	const bool folded = d.closed();
	d.piano();
	findVisible<SequencerDock>(*d.editor, [](const auto &) { return true; })->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
	frames(*d.editor);
	check(folded && d.closed() && d.blank(), "its own button and Escape close it as well");
	d.piano();
	press(*d.editor, "Use Drone roll");
	frames(*d.editor);
	check(d.opened() && d.roll() == RollKind::Drone, "the drone is chosen: it opens");
	d.close();
	d.piano();
	check(d.opened(), "from then on, a click opens it at once");
	d.close();

	// From pattern to pattern, and from scene to scene.
	d.pattern(1);
	check(d.roll() == RollKind::Drone && d.blank() && data.phrases.edit(data.shown(0)).notes.empty(), "a blank pattern is a drone too, and still blank");
	check(named<LanePhrase>(*d.editor, "m1_lane_phrase") != nullptr, "its track shows it");
	d.piano();
	check(d.opened(), "and its roll opens at once");
	d.pattern(2);
	check(d.opened() && d.roll() == RollKind::Drone && d.blank(), "so does the next one, the roll being open");
	d.close();
	d.module(1);
	d.piano(1);
	press(*d.editor, "Use Piano roll");
	d.close();
	d.scene(1);
	check(d.roll(0) == RollKind::Drone && d.roll(1) == RollKind::Piano && d.roll(2) == RollKind::Steps && d.blank(0) && d.blank(1), "in another scene each track keeps its own");
	check(!data.isEdited(1) && !d.redo(), "the scene is not marked, and there is nothing to do again");
	d.scene(0);
	d.module(0);

	// What was written, what was chosen.
	data.steps({0, 0, 3})[0].gate.store(true);
	d.pattern(3);
	check(d.roll() == RollKind::Steps, "a pattern that holds steps keeps them");
	auto notes = RollSwitch::blank(RollKind::Piano, data.trackGrid(PatternId{0, 0, 4}));
	notes.notes = {{0.0, 1.0, 60, 0.8f}};
	data.phrases.set({0, 0, 4}, notes);
	d.pattern(1);
	d.pattern(4);
	check(d.roll() == RollKind::Piano && !d.blank(), "one that holds notes keeps its piano roll");
	d.pattern(1);
	check(d.roll() == RollKind::Piano && d.blank(), "a blank one follows the track again, and takes that one");
	d.pattern(0);
	d.pattern(5);
	d.piano();
	press(*d.editor, "Roll");
	press(*d.editor, "Use Steps");
	frames(*d.editor);
	check(d.closed() && d.roll() == RollKind::Steps, "Steps brings the track back to its steps");
	d.pattern(0);
	const bool drone = d.roll() == RollKind::Drone;
	d.pattern(5);
	check(drone && d.roll() == RollKind::Steps, "chosen on purpose, a blank pattern keeps them");
	d.piano();
	check(d.asks(), "and the next click asks again");
	d.close();
	d.pattern(0);
	d.pattern(6);
	d.piano();
	press(*d.editor, "Roll");
	press(*d.editor, "Use Drone roll");
	d.close();
	d.pattern(4);
	d.pattern(6);
	check(d.roll() == RollKind::Drone, "so does the one it had borrowed, once it is chosen");

	// Cleared, undone, done again.
	d.pattern(4);
	d.keys(0).act(SlotMenu::Act::Clear, data.shown(0));
	frames(*d.editor);
	answer(*d.editor, "Clear");
	check(d.roll() == RollKind::Piano && d.blank(), "cleared, a pattern stays in its roll");
	check(d.undo() && data.phrases.edit({0, 0, 4}).notes.size() == 1 && d.redo() && d.blank() && d.roll() == RollKind::Piano, "undone, then cleared again");
	d.pattern(3);
	d.pattern(7);
	const bool steps = d.roll() == RollKind::Steps && d.blank();
	d.piano();
	press(*d.editor, "Use Drone roll");
	d.close();
	const bool taken = d.roll() == RollKind::Drone && !d.blank();
	check(steps && taken && d.undo() && d.roll() == RollKind::Steps && d.blank(), "a choice undone gives the steps back");
	d.scene(2);
	d.pattern(2);
	d.scene(0);
	d.pattern(0);
	d.scene(2);
	data.steps({2, 2, 0})[0].gate.store(true);
	findVisible<SceneSelector>(*d.editor, [](const auto &) { return true; })->act(SlotMenu::Act::Clear, 2);
	frames(*d.editor);
	answer(*d.editor, "Clear");
	check(!data.isEdited(2) && d.roll(1) == RollKind::Piano, "a scene that is cleared leaves its tracks in their rolls");
	d.scene(0);

	// Over the steps, without leaving them.
	d.module(2);
	data.steps(2)[4].gate.store(true);
	d.piano(2);
	const bool offered = d.asks();
	press(*d.editor, "Use Steps");
	frames(*d.editor);
	const auto told = data.phrases.edit(data.shown(2)).notes;
	check(offered && d.opened() && d.roll(2) == RollKind::Steps && !told.empty() && told.front().start == 1.0 && data.steps(2)[4].gate.load(), "a track with steps opens a roll over them, for its curves");
	d.close();
	d.piano(2);
	check(d.asks(), "and asks again the next time");
	d.close();
	d.module(0);

	// The dice of every track also draw in a blank roll.
	data.phrases.set({0, 0, 4}, notes);
	d.pattern(4);
	d.pattern(1);
	const bool empty = d.blank() && d.roll() == RollKind::Piano;
	press(*d.editor, "random_all");
	frames(*d.editor);
	check(empty && data.phrases.edit(data.shown(0)).notes.size() > 1 && d.roll() == RollKind::Piano && d.undo() && d.blank() && d.roll() == RollKind::Piano, "the dice of every track fill a blank roll, and one undo empties it");

	// What was copied goes to a blank pattern the way it was written.
	auto &dock = *findVisible<SequencerDock>(*d.editor, [](const auto &) { return true; });
	const auto key = [&](int code)
	{
		dock.keyPressed(juce::KeyPress(code, juce::ModifierKeys::commandModifier, 0));
		frames(*d.editor);
	};
	d.pattern(3);
	key('C');
	d.pattern(4);
	d.pattern(1);
	const bool lent = d.blank() && d.roll() == RollKind::Piano;
	key('V');
	check(lent && d.roll() == RollKind::Steps && data.steps(0)[0].gate.load() && d.undo() && d.blank(), "steps are pasted as steps, whatever roll the pattern had borrowed");
	d.pattern(4);
	key('C');
	d.pattern(3);
	d.pattern(1);
	const bool plain = d.blank() && d.roll() == RollKind::Steps;
	key('V');
	check(plain && d.roll() == RollKind::Piano && data.phrases.edit(data.shown(0)).notes.size() == 1 && d.undo() && d.blank(), "and notes as notes, on a track that plays its steps");
	d.pattern(3);
	key('V');
	check(d.roll() == RollKind::Steps && data.steps(0)[0].gate.load(), "a pattern that is written takes only its own kind");

	// Saved, opened again.
	d.pattern(0);
	d.pattern(2);
	juce::MemoryBlock kept;
	d.processor->getStateInformation(kept);
	const bool here = d.roll() == RollKind::Drone && d.blank();
	{
		auto another = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-roll-ui"));
		another->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
		auto &its = another->getSequencerData();
		check(here && its.shown(0) == PatternId{0, 0, 2} && its.rollOf(its.shown(0)) == RollKind::Drone && !its.isEdited(its.shown(0)), "saved and opened again, a blank drone is there, still blank");
	}
	{
		auto fresh = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-roll-ui"));
		fresh->getSequencerData().choose({0, 0, 5});
		juce::MemoryBlock other;
		fresh->getStateInformation(other);
		d.processor->setStateInformation(other.getData(), static_cast<int>(other.getSize()));
		frames(*d.editor);
		check(data.shown(0) == PatternId{0, 0, 5} && d.roll() == RollKind::Steps && d.blank(), "another project takes nothing from the last one");
		d.processor->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
		frames(*d.editor);
	}

	// A tanpura that plays by itself has no pattern to follow.
	auto &state = d.processor->getAPVTS();
	set(state, "m4_geom", static_cast<float>(GEOM_STRING));
	set(state, "m4_exciter", static_cast<float>(ExciterPluck));
	set(state, "m4_string_set", static_cast<float>(Tanpura));
	set(state, "m4_tanpura_auto", 1.0f);
	d.module(3);
	d.scene(3);
	check(data.phrases.get({3, 3, 0}) == nullptr, "a tanpura that plays by itself is left alone");
	set(state, "m4_tanpura_auto", 0.0f);
	d.scene(0);
	d.module(0);

	// Reached while the song plays: launched live, or by a key that plays the scenes, nobody watching.
	d.pattern(0);
	VirtualKeyboard song(*d.processor);
	song.settle(300);
	data.liveMode.store(true);
	data.phrases.restore({0, 0, 2}, nullptr);
	press(*d.editor, "Play");
	song.wait(0.3);
	d.pattern(2);
	const bool waits = data.shown(0).pattern == 0;
	song.wait(2.0);
	frames(*d.editor);
	check(waits && data.shown(0).pattern == 2 && d.roll() == RollKind::Drone && d.blank(), "launched live, a blank pattern takes it when it starts");
	press(*d.editor, "Play");
	song.wait(0.1);
	data.liveMode.store(false);
	d.editor.reset();
	data.selectScene(5);
	for (int i = 0; i < 100 && data.rollOf(data.shown(0)) != RollKind::Drone; ++i)
	{
		juce::Thread::sleep(10);
		flushChanges();
	}
	check(data.rollOf(data.shown(0)) == RollKind::Drone, "and so it does with the window closed");

	std::printf("%s\n", failures == 0 ? "ALL PASSED" : "FAILED");
	return failures == 0 ? 0 : 1;
}
