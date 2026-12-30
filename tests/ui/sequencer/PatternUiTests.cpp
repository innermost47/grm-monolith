// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/EditorHarness.hpp"
#include "core/tuning/MusicalScales.h"
#include "core/rolls/PhraseEdit.h"
#include "widgets/dice/DrawMenu.h"
#include "widgets/dice/KeyChoice.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/SequencerDock.h"

// The patterns of each track under the hand (SCENES): eight keys on its line, the one that is shown, the one that is heard until its
// bar comes, and what the menu does.
namespace
{
	using namespace grmtest::editor;
	using namespace instrument;
	using Act = SlotMenu::Act;
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-pattern-ui"));
	auto editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
	auto &data = processor->getSequencerData();
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	openAside(*editor);
	showView(*processor, *editor, MainView::Overview);
	frames(*editor);
	const auto keys = [&](int track) { return named<PatternKeys>(*editor, "m" + juce::String(track + 1) + "_patterns"); };
	const auto pick = [&](int track, int slot)
	{
		auto &row = keys(track)->getRow();
		const auto at = row.slotBounds(slot).getCentre();
		dragMouse(row, at, at);
		frames(*editor);
	};
	const auto place = [&](int track) { return editor->getLocalArea(&keys(track)->getRow(), keys(track)->getRow().slotBounds(3).toNearestInt()); };

	bool aligned = true;
	for (int t = 0; t < place::SEATED; ++t)
		aligned &= keys(t) != nullptr && place(t).getX() == place(0).getX() && place(t).getWidth() >= 11 && place(t).getHeight() >= 16;
	check(aligned, "every track has its eight keys, one under the other");
	if (!aligned)
		return 1;

	check(editor->getLocalArea(keys(0), keys(0)->getLocalBounds()).getBottom() < editor->getLocalArea(keys(0)->getParentComponent(), keys(0)->getParentComponent()->getLocalBounds()).getCentreY(), "at the top of the open track, beside its name");
	data.steps(0)[0].gate.store(true);
	pick(0, 2);
	check(data.shown(0) == PatternId{0, 0, 2} && !data.steps(0)[0].gate.load() && data.shown(1).pattern == 0, "a click shows another one, on this track alone");
	data.steps(0)[5].gate.store(true);
	auto &row = keys(0)->getRow();
	check(row.look(0).used && row.look(2).used && !row.look(3).used && row.look(2).shown && !row.look(2).waiting, "those that hold something are marked");
	data.heard[0].store(PatternId{0, 0, 0}.index()); // the song plays the first one until its bar
	check(row.look(2).shown && !row.look(2).waiting, "outside Live the new selection never queues");
	data.liveMode.store(true);
	check(row.look(0).heard && row.look(2).waiting && row.look(0).shown, "until its bar comes, the one that is heard stays lit and the other waits");
	data.liveMode.store(false);
	data.heard[0].store(-1);

	auto &second = *keys(1);
	second.act(Act::Copy, {0, 0, 2});
	keys(0)->act(Act::Copy, {0, 0, 2});
	second.act(Act::Paste, {0, 1, 4});
	check(data.steps({0, 1, 4})[5].gate.load() && data.shown(1).pattern == 4, "one is pasted on another track, and shown");
	second.act(Act::Clone, {0, 1, 4});
	check(data.steps({0, 1, 5})[5].gate.load() && data.shown(1).pattern == 5, "a clone goes to the next one");
	second.act(Act::Clear, {0, 1, 4});
	frames(*editor);
	check(data.isEdited(PatternId{0, 1, 4}) && answer(*editor, "Clear") && !data.isEdited(PatternId{0, 1, 4}) && data.isEdited(PatternId{0, 1, 5}), "clearing one asks first");
	check(processor->edits().move(false) && data.isEdited(PatternId{0, 1, 4}) && data.shown(1).pattern == 4 && processor->edits().move(false) && !data.isEdited(PatternId{0, 1, 5}) && data.isEdited(PatternId{0, 1, 4}), "undo gives it back, and shows it");

	// Under its keys, what is done to the pattern that is shown.
	pick(0, 2);
	auto &first = data.steps(0)[5];
	const int note = first.note.load();
	check(press(*editor, "m1_pattern_octave_up") && first.note.load() == note + 12 && press(*editor, "m1_pattern_down") && first.note.load() == note + 11, "all its notes go up an octave, then down a semitone");
	check(press(*editor, "m1_pattern_clone") && data.shown(0).pattern == 3 && data.steps(0)[5].note.load() == note + 11, "it is cloned without a menu");
	frames(*editor);
	check(press(*editor, "m1_pattern_clear") && answer(*editor, "Clear") && !data.isEdited(data.shown(0)), "and cleared, after a yes");
	frames(*editor);
	auto *copies = named<juce::Button>(*editor, "m1_pattern_copy"), *pastes = named<juce::Button>(*editor, "m1_pattern_paste");
	check(copies != nullptr && !copies->isEnabled() && pastes != nullptr && pastes->isEnabled() && press(*editor, "m1_pattern_paste") && data.isEdited(data.shown(0)), "a blank one has nothing to copy, and takes what was copied");
	pick(0, 2);

	// The dice draw in the key that is chosen under it.
	auto *key = named<KeyChoice>(*editor, "m1_key");
	check(key != nullptr && !key->getBounds().isEmpty(), "the key is there, under the tools");
	if (key != nullptr)
		key->take(2, MusicalScales::find("Dorian"));
	const auto &dorian = MusicalScales::all()[static_cast<std::size_t>(data.keyScale.load())];
	check(press(*editor, "m1_pattern_dice"), "the dice is pressed");
	int written = 0;
	bool inKey = true;
	for (int i = 0; i < data.trackGrid(0).count(); ++i)
		if (const auto &step = data.steps(0)[static_cast<std::size_t>(i)]; step.gate.load())
		{
			++written;
			inKey &= dorian.has(step.note.load() - 2);
		}
	check(written > 1 && inKey && dorian.name == "Dorian", "every random note is in D Dorian");
	processor->edits().move(false);
	frames(*editor);

	// The rhythm alone, in the silences of another track.
	auto *rules = named<DrawMenu>(*editor, "m1_draw_rules");
	check(rules != nullptr && !rules->getBounds().isEmpty(), "how it draws stands beside the key");
	if (rules != nullptr)
	{
		for (int i = 0; i < data.trackGrid(1).count(); ++i)
			data.steps(1)[static_cast<std::size_t>(i)].gate.store(i % 2 == 0);
		for (const int item : {DrawMenu::What + DrawRhythm, DrawMenu::Other + 1, DrawMenu::Beside + DrawAnswers})
			rules->take(item);
		constexpr int TURNS = 60; // it is chance: enough of them to tell it from a habit
		int over = 0, own = 0;
		for (int turn = 0; turn < TURNS; ++turn)
		{
			press(*editor, "m1_pattern_dice");
			frames(*editor, 1);
			for (int i = 0; i < data.trackGrid(0).count(); ++i)
				if (data.steps(0)[static_cast<std::size_t>(i)].gate.load())
					++(i % 2 == 0 ? over : own);
		}
		std::printf("    %d strokes in the silences of the other track, %d on its own\n", own, over);
		check(own > 1.7 * over && rules->said() == "Random rhythm, answering Beta", "its rhythm answers the other track");
		for (int turn = 0; turn < TURNS; ++turn)
			processor->edits().move(false);
		for (const int item : {DrawMenu::What + DrawAll, static_cast<int>(DrawMenu::Alone)})
			rules->take(item);
		data.clearTrack(1);
		frames(*editor);
	}

	// In a phrase too: its notes, not its curves, those a hand wrote too.
	const auto id = data.shown(0);
	auto phrase = PhraseEdit::fromSteps(data.steps(0), data.trackGrid(0));
	phrase.curve(LfoForce) = {{0.0, 0.25f}, {2.0, 0.75f}};
	const auto notes = phrase.notes;
	data.phrases.set(id, phrase);
	frames(*editor);
	check(press(*editor, "m1_pattern_dice") && question(*editor) == nullptr && data.phrases.get(id)->notes != notes, "it replaces the notes of a phrase without a question");
	const auto drawn = data.phrases.get(id);
	bool phraseInKey = !drawn->notes.empty() && drawn->notes != notes;
	for (const auto &note : drawn->notes)
		phraseInKey &= dorian.has(note.note - 2) && note.end() <= drawn->length + 1e-9;
	check(phraseInKey && drawn->curve(LfoForce).size() == 2 && drawn->length == phrase.length, "the notes are drawn in the key, the curves stay");
	frames(*editor);
	check(press(*editor, "m1_pattern_dice") && data.phrases.get(id) != drawn, "and draws again without asking");
	frames(*editor);
	processor->edits().move(false);
	processor->edits().move(false);
	check(data.phrases.get(id)->notes == notes, "undone, the notes are back");
	data.phrases.set(id, Phrase{});
	frames(*editor);

	// With the roll open, its keys are in its bar, and each pattern has its own phrase.
	editor->setSize(1500, 940);
	frames(*editor);
	enterRoll(*editor, 0);
	auto *opened = named<PhraseEditor>(*editor, "Phrase editor");
	check(opened != nullptr, "the roll opens on the pattern that is shown");
	if (opened != nullptr)
	{
		auto *inRoll = findVisible<PatternKeys>(*opened, [](const auto &) { return true; });
		check(inRoll != nullptr, "its keys are there too");
		if (inRoll != nullptr)
		{
			const auto at = inRoll->getRow().slotBounds(6).getCentre();
			dragMouse(inRoll->getRow(), at, at);
			frames(*editor);
			check(data.shown(0).pattern == 6 && data.phrases.enabled({0, 0, 6}) && data.phrases.edit({0, 0, 6}).notes.empty() && !data.isEdited(PatternId{0, 0, 6}) && !data.phrases.enabled({0, 0, 3}), "a new pattern opens a blank roll, the others are left as they were");
		}
	}
	if (argc > 1)
		preview(*editor, argv[1]);

	// The scene that is chosen brings its own patterns.
	auto *scenes = findVisible<SceneSelector>(*editor, [](const auto &) { return true; });
	auto *slots = scenes != nullptr ? named<SlotRow>(*scenes, "Scene keys") : nullptr;
	check(slots != nullptr, "the scenes are over the tracks");
	if (slots != nullptr)
	{
		const auto go = [&](int slot)
		{
			const auto at = slots->slotBounds(slot).getCentre();
			dragMouse(*slots, at, at);
			frames(*editor);
		};
		go(1);
		const bool blank = data.editedScene.load() == 1 && data.shown(0) == PatternId{1, 0, 0};
		go(0);
		check(blank && data.shown(0) == PatternId{0, 0, 6} && slots->look(0).used && slots->look(0).shown, "another scene starts on its first patterns, and this one finds its own again");
	}
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
