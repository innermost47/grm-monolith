// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/EditorHarness.hpp"
#include "widgets/PatternKeys.h"
#include "widgets/PhraseEditor.h"
#include "widgets/PhraseRoll.h"
#include "widgets/RollPicker.h"
#include "widgets/SceneSelector.h"
#include "widgets/SequencerDock.h"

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
	check(row.look(0).heard && row.look(2).waiting && !row.look(0).shown, "until its bar comes, the one that is heard stays lit and the other waits");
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

	// With the roll open, its keys are in its bar, and each pattern has its own phrase.
	editor->setSize(1500, 940);
	frames(*editor);
	press(*editor, "m1_phrase");
	frames(*editor);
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
			check(data.shown(0).pattern == 6 && data.phrases.enabled({0, 0, 6}) && data.phrases.edit({0, 0, 6}).notes.empty() && !data.phrases.enabled({0, 0, 2}), "a new pattern opens a blank roll, the others are left as they were");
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
