// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// Patterns launched live (LIVE-PATTERN), as the artist does it: a click while the song plays, what is on the screen until the bar
// comes, what is there after it, and all that may happen in between. The song runs for real, block after block.
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "widgets/rolls/NoteGridPicker.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/steps/StepEditor.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/sequencer/tracks/TrackGlance.h"
#include <set>

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr double BAR = 2.0; // s, at 120 to the minute
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Stage
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-live-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		SequencerData &data = processor->getSequencerData();
		VirtualKeyboard song{*processor}; // nobody plays: it lets the time go by

		Stage()
		{
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
			for (int slot : {0, 2, 4}) // one step in each: the first, the third, the fifth
				data.steps({0, 0, slot})[static_cast<std::size_t>(slot)].gate.store(true);
			song.settle(300);
			frames(*editor);
		}

		SlotRow &keys(int track) { return named<PatternKeys>(*editor, "m" + juce::String(track + 1) + "_patterns")->getRow(); }
		SlotLook look(int slot, int track = 0) { return keys(track).look(slot); }
		void click(int slot, int track = 0)
		{
			auto &row = keys(track);
			const auto at = row.slotBounds(slot).getCentre();
			dragMouse(row, at, at);
			frames(*editor);
		}
		void wait(double bars)
		{
			song.wait(bars * BAR);
			frames(*editor);
		}
		void live(bool on)
		{
			if (auto *switched = button(*editor, "LIVE"); switched != nullptr && switched->getToggleState() != on)
				switched->setToggleState(on, juce::sendNotificationSync);
			frames(*editor);
			if (data.liveMode.load() != on)
				check(false, "Live is switched");
		}
		void play(bool on)
		{
			if (data.isPlaying.load() != on)
				press(*editor, "Play");
			wait(0.02); // the next block hears it
		}
		bool shows(int slot, int track = 0) { return data.shown(track).pattern == slot && look(slot, track).shown; }
		bool hears(int slot, int track = 0) { return look(slot, track).heard && data.heardOn(track).pattern == slot; }
		bool awaits(int slot, int track = 0) { return look(slot, track).waiting; }
		// From the start of a bar, with this pattern under the hand.
		void begin(int slot)
		{
			play(false);
			live(true);
			click(slot);
			play(true);
			wait(0.3);
		}
		TrackLane &lane() { return *named<TrackLane>(*editor, "m1_track"); }
	};
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Stage s;
	auto &data = s.data;

	// The flow itself.
	s.begin(0);
	check(s.shows(0) && s.hears(0), "the song plays the first pattern, and shows it");
	s.click(2);
	check(s.awaits(2) && !s.look(2).shown && s.shows(0) && s.hears(0), "a click on the third: it waits, the first one stays on the screen");
	auto &row = s.keys(0);
	std::set<juce::String> pictures;
	for (int i = 0; i < 12; ++i)
	{
		frames(*s.editor, 5);
		const auto picture = row.createComponentSnapshot(row.slotBounds(2).getSmallestIntegerContainer());
		juce::MemoryOutputStream bytes;
		juce::PNGImageFormat().writeImageToStream(picture, bytes);
		pictures.insert(bytes.getMemoryBlock().toBase64Encoding());
	}
	check(pictures.size() == 2, "its key blinks");
	const int step = data.stepOf(0);
	s.wait(0.3);
	check(s.shows(0) && data.stepOf(0) > step, "the first one goes on, its playhead too");
	if (argc > 1)
		preview(*s.editor, argv[1]);
	s.wait(0.5);
	check(s.shows(2) && s.hears(2) && !s.awaits(2) && !s.look(0).shown, "at the bar the third is heard, and appears");
	const auto drawn = [&] { return data.steps(0)[2].gate.load() && !data.steps(0)[0].gate.load(); };
	check(drawn(), "its steps are those of the track");

	s.begin(0);
	s.click(2);
	s.click(2);
	const bool taken = !s.awaits(2) && s.shows(0);
	s.wait(1.0);
	check(taken && s.shows(0) && s.hears(0), "a second click takes it back: nothing changes at the bar");
	s.click(2);
	s.click(4);
	const bool replaced = s.awaits(4) && !s.awaits(2);
	s.wait(1.0);
	check(replaced && s.shows(4) && s.hears(4), "a click on another one takes its place");
	s.click(2);
	s.click(4);
	check(!s.awaits(2) && !s.awaits(4) && s.shows(4), "a click on the one that plays takes back the one that waits");
	s.click(1);
	s.wait(1.0);
	check(s.shows(1) && !data.isEdited(data.shown(0)), "a blank one is launched like the others");

	// Without Live there is no queued launch, even in the middle of a bar.
	s.begin(0);
	s.live(false);
	s.click(2);
	check(s.shows(2) && !s.awaits(2), "without Live, it is shown without a queue");
	s.wait(0.01);
	check(s.shows(2) && s.hears(2), "the audio switches before the next step");
	s.begin(0);
	s.click(2);
	s.live(false);
	s.wait(0.01);
	check(s.shows(2) && s.hears(2) && !s.awaits(2), "switching Live off applies the pending request");
	s.live(true);
	check(s.shows(2) && !s.awaits(2), "switching Live on again keeps the launched pattern");

	// At rest.
	s.begin(0);
	s.click(2);
	s.play(false);
	check(s.shows(2) && !s.awaits(2), "stopped meanwhile, the song shows the one it will start with");
	s.click(4);
	check(s.shows(4), "at rest, a click shows it at once");
	s.play(true);
	check(s.shows(4) && s.hears(4), "and the song starts with it");

	// A hand at work when the bar comes.
	s.begin(0);
	s.click(2);
	const juce::ModifierKeys left(juce::ModifierKeys::leftButtonModifier);
	const auto from = s.lane().field(6).getCentre(), to = from + juce::Point<float>(70.0f, 0.0f);
	s.lane().mouseDown(mouse(s.lane(), from, from, left, 1, false));
	const float force = data.steps({0, 0, 0})[6].velocity.load();
	s.wait(1.0);
	const bool stayed = s.hears(2) && s.shows(0);
	s.lane().mouseDrag(mouse(s.lane(), to, from, left, 1, true));
	s.lane().mouseUp(mouse(s.lane(), to, from, left, 1, true));
	frames(*s.editor);
	check(stayed && data.steps({0, 0, 0})[6].gate.load() && data.steps({0, 0, 0})[6].velocity.load() > force && !data.steps({0, 0, 2})[6].gate.load(), "a stroke drawn across the bar ends in the pattern where it began");
	check(s.shows(2), "then the one that plays appears");
	s.click(4);
	check(s.processor->edits().move(false) && !data.steps({0, 0, 0})[6].gate.load() && s.awaits(4) && s.shows(2), "undone, it launches nothing");
	s.processor->edits().move(true);
	s.wait(1.0);
	check(data.steps({0, 0, 0})[6].gate.load() && s.shows(4), "nor when it is done again");
	s.processor->edits().move(false);

	// A window open on a step, a question about a pattern.
	// JUCE closes the window of a step a fifth of a second after another application has come to the front, which is no fault of the
	// pattern: it opens just before the bar, and again if it was closed.
	const auto opened = [&s] { return findVisible<StepEditor>(*s.editor, [](const auto &) { return true; }); };
	bool opens = false;
	for (int attempt = 0; attempt < 8 && opened() == nullptr; ++attempt)
	{
		s.begin(0);
		s.click(2);
		s.wait(0.55); // begun a third of a bar in
		const auto note = s.lane().noteBounds(0).getCentre();
		dragMouse(s.lane(), note, note);
		frames(*s.editor);
		opens |= opened() != nullptr;
		s.wait(0.25);
	}
	auto *window = opened();
	auto *notes = window != nullptr ? findVisible<NoteGridPicker>(*window, [](const auto &) { return true; }) : nullptr;
	check(opens && notes != nullptr, "the window of a step opens");
	check(s.hears(2) && s.shows(0), "while it is open, its pattern stays in sight");
	if (notes != nullptr)
	{
		const int before = data.steps({0, 0, 0})[0].note.load(), other = data.steps({0, 0, 2})[0].note.load();
		const auto at = notes->getLocalBounds().getRelativePoint(0.5f, 0.2f).toFloat();
		notes->mouseUp(mouse(*notes, at, at, left, 1, false));
		frames(*s.editor);
		check(data.steps({0, 0, 0})[0].note.load() != before && data.steps({0, 0, 2})[0].note.load() == other, "the note goes to the step it was opened on");
	}
	if (auto *still = opened())
		still->findParentComponentOfClass<juce::CallOutBox>()->dismiss();
	frames(*s.editor);
	check(s.shows(2), "closed, the one that plays appears");

	s.begin(0);
	s.click(2);
	press(*s.editor, "m1_pattern_clear");
	s.wait(1.0);
	const bool asked = question(*s.editor) != nullptr && s.shows(0) && s.hears(2);
	check(asked && answer(*s.editor, "Clear") && !data.isEdited(PatternId{0, 0, 0}) && data.isEdited(PatternId{0, 0, 2}) && s.shows(2), "a question is about the pattern that was in sight");
	s.processor->edits().move(false);
	check(data.isEdited(PatternId{0, 0, 0}) && s.shows(2) && !s.awaits(0), "undo gives it back without launching it");

	// What is done meanwhile is done to what is in sight, and launches nothing.
	s.begin(0);
	s.click(2);
	const bool tools = press(*s.editor, "m1_pattern_copy") && press(*s.editor, "m1_pattern_dice");
	frames(*s.editor);
	int drawnSteps = 0;
	for (const auto &one : data.steps({0, 0, 0}))
		drawnSteps += one.gate.load();
	check(tools && drawnSteps > 1 && s.awaits(2) && s.shows(0), "the dice draw in the pattern that is in sight");
	named<PatternKeys>(*s.editor, "m1_patterns")->act(SlotMenu::Act::Paste, {0, 0, 5});
	frames(*s.editor);
	check(data.isEdited(PatternId{0, 0, 5}) && s.awaits(2) && s.shows(0), "one pasted out of sight waits to be asked for");
	check(press(*s.editor, "m1_pattern_clone") && s.awaits(2) && s.shows(0) && data.isEdited(PatternId{0, 0, 1}), "so does a clone");
	s.wait(1.0);
	check(s.shows(2), "the one that was asked for comes at its bar");
	for (int i = 0; i < 3; ++i)
		s.processor->edits().move(false);

	// A longer track, and a scene that is launched.
	s.play(false);
	data.patterns.write({0, 1, 0}).bars.store(3);
	data.steps({0, 1, 3})[0].gate.store(true);
	s.begin(0);
	s.click(3, 1);
	check(s.awaits(3, 1) && s.shows(0, 1), "a track of three bars waits as well");
	s.wait(1.0);
	check(s.shows(3, 1) && s.shows(0), "for the next bar, not for its own end; the others go on");

	s.begin(0);
	auto *scenes = findVisible<SceneSelector>(*s.editor, [](const auto &) { return true; });
	auto &places = *named<SlotRow>(*scenes, "Scene keys");
	const auto launch = [&](int slot)
	{
		const auto at = places.slotBounds(slot).getCentre();
		dragMouse(places, at, at);
		frames(*s.editor);
	};
	s.click(2);
	launch(1);
	check(places.look(1).waiting && s.awaits(2) && data.editedScene.load() == 0, "a scene and a pattern wait together");
	s.wait(1.0);
	check(data.editedScene.load() == 1 && s.shows(0) && s.hears(0) && data.heardOn(0).scene == 1, "the scene comes with its own patterns");
	launch(0);
	s.wait(1.0);
	check(data.editedScene.load() == 0 && s.shows(2) && s.hears(2), "the first one comes back with the pattern that was asked for");

	s.begin(0);
	press(*s.editor, "m2_launch");
	s.wait(1.0);
	s.click(2);
	auto *glance = named<TrackGlance>(*s.editor, "m2_glance");
	bool immediate = glance && !data.tracks[1].running.load();
	for (int slot = 0; slot < SEQ_PATTERNS; ++slot)
	{
		data.steps({0, 1, slot})[0].gate.store(slot % 2 != 0);
		s.click(slot, 1);
		immediate = immediate && s.shows(slot, 1) && !s.awaits(slot, 1) && !s.hears(slot, 1)
			&& glance->getMarks().empty() == (slot % 2 == 0);
	}
	check(immediate && s.shows(0) && s.awaits(2), "a stopped track shows all eight patterns while the playing track waits");
	s.click(7, 1);
	check(s.shows(7, 1), "a second click on a stopped track keeps the selection");
	press(*s.editor, "m2_launch");
	s.wait(1.0);
	check(s.hears(7, 1) && s.shows(7, 1) && s.hears(2), "both choices are heard at the bar");

	auto &lane = s.lane();
	auto *drawnLane = new Redrawn(lane);
	lane.setCachedComponentImage(drawnLane);
	for (bool playing : {false, true})
	{
		s.play(playing);
		for (const auto *name : {"m1_pattern_dice", "random_all"})
		{
			drawnLane->full = 0;
			const bool clicked = press(*s.editor, name);
			frames(*s.editor, 1);
			check(clicked && drawnLane->full > 0, "dice redraw the entire lane before the next audio block");
			drawnLane->full = 0;
			const bool undone = s.processor->edits().move(false);
			frames(*s.editor, 1);
			check(undone && drawnLane->full > 0, "undo redraws the lane without moving the playhead");
		}
	}
	lane.setCachedComponentImage(nullptr);
	std::printf("%s\n", failures == 0 ? "ALL PASSED" : "FAILED");
	return failures == 0 ? 0 : 1;
}
