// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The dice, and the tracks that follow the one they listen to (DICE-FOLLOW), as the composer throws them: at rest, while the song plays,
// on one track, on all of them.
#include "support/EditorHarness.hpp"
#include "support/VirtualKeyboard.hpp"
#include "core/PatternBank.h"
#include "core/PhraseEdit.h"
#include "core/StringSetConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
#include "widgets/DrawMenu.h"
#include "widgets/PatternKeys.h"
#include "widgets/TrackLane.h"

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
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-dice-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		SequencerData &data = processor->getSequencerData();

		Studio()
		{
			openAside(*editor);
			editor->setSize(1500, 940);
			showView(*processor, *editor, MainView::Overview);
			frames(*editor);
		}

		void module(int which)
		{
			processor->viewState().module.store(which);
			frames(*editor);
		}
		void pattern(int slot, int track = 0)
		{
			auto &row = named<PatternKeys>(*editor, "m" + juce::String(track + 1) + "_patterns")->getRow();
			const auto at = row.slotBounds(slot).getCentre();
			dragMouse(row, at, at);
			frames(*editor);
		}
		// The menu beside the key of a track, whose items are taken one after the other.
		DrawMenu &rules(int track)
		{
			module(track);
			return *named<DrawMenu>(*editor, "m" + juce::String(track + 1) + "_draw_rules");
		}
		void tell(int track, std::initializer_list<int> items)
		{
			auto &menu = rules(track);
			for (const int item : items)
				menu.take(item);
			module(0);
		}
		bool offers(int track, int item)
		{
			const auto menu = rules(track).choices();
			for (juce::PopupMenu::MenuItemIterator it(menu); it.next();)
				if (it.getItem().itemID == item)
					return it.getItem().isEnabled;
			return false;
		}
		bool dice(int track = 0)
		{
			module(track);
			const bool thrown = press(*editor, "m" + juce::String(track + 1) + "_pattern_dice");
			frames(*editor);
			return thrown;
		}
		std::vector<StepValues> steps(PatternId id) const
		{
			std::vector<StepValues> all;
			for (const auto &one : std::as_const(data).steps(id))
				all.push_back(PatternBank::read(one));
			return all;
		}
		std::vector<bool> strokes(PatternId id) const
		{
			std::vector<bool> all;
			for (int i = 0; i < data.trackGrid(id).count(); ++i)
				all.push_back(std::as_const(data).steps(id)[static_cast<std::size_t>(i)].gate.load());
			return all;
		}
		bool undo() { const bool done = processor->edits().move(false); frames(*editor); return done; }
		bool redo() { const bool done = processor->edits().move(true); frames(*editor); return done; }
	};

	// What share of the strokes of one are on those of the other.
	double shared(const std::vector<bool> &one, const std::vector<bool> &other)
	{
		int played = 0, together = 0;
		for (std::size_t i = 0; i < one.size(); ++i)
			if (one[i])
			{
				++played;
				together += other[i % other.size()] ? 1 : 0;
			}
		return played > 0 ? static_cast<double>(together) / played : 0.0;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Studio s;
	auto &data = s.data;
	const PatternId alpha{0, 0, 0}, beta{0, 1, 0}, gamma{0, 2, 0}, delta{0, 3, 0};
	constexpr int TURNS = 40; // it is chance: enough of them to tell it from a habit

	// The option, in the menu of the track that listens.
	check(!s.offers(1, DrawMenu::Follow), "a track that listens to nobody has nobody to follow");
	s.tell(1, {DrawMenu::Other + 0, DrawMenu::Follow});
	s.tell(2, {DrawMenu::Other + 0});
	check(s.offers(1, DrawMenu::Follow) && data.tracks[1].draw.follows(0) && !data.tracks[2].draw.follows(0), "Beta follows Alpha, Gamma only listens to it");
	check(s.rules(1).said() == "Random rhythm and notes, answering Alpha, drawn again with it", "the menu says so");
	s.module(0);
	s.dice(2); // both have something to lose
	s.dice(1);
	const auto itsTooltip = [&] { s.module(0); return named<IconButton>(*s.editor, "m1_pattern_dice")->getTooltip(); };
	check(itsTooltip().endsWith("follow it: Beta") && !data.isEdited(alpha), "the dice of Alpha tell who comes with it, those of Beta leave Alpha as it is");

	// At rest.
	const auto a = s.steps(alpha), b = s.steps(beta), g = s.steps(gamma);
	check(s.dice() && s.steps(alpha) != a && s.steps(beta) != b && s.steps(gamma) == g, "Alpha is drawn, Beta answers, Gamma stays");
	const auto a2 = s.steps(alpha), b2 = s.steps(beta);
	check(s.undo() && s.steps(alpha) == a && s.steps(beta) == b, "one undo takes both back");
	check(s.redo() && s.steps(alpha) == a2 && s.steps(beta) == b2, "and one redo gives both again");
	double fresh = 0.0, stale = 0.0;
	for (int turn = 0; turn < TURNS; ++turn)
	{
		const auto before = s.strokes(alpha);
		s.dice();
		fresh += shared(s.strokes(beta), s.strokes(alpha)) / TURNS;
		stale += shared(s.strokes(beta), before) / TURNS;
	}
	std::printf("    strokes of Beta on those of Alpha: %.0f %% as it is now, %.0f %% as it was before\n", 100.0 * fresh, 100.0 * stale);
	check(fresh < 0.3 && fresh < 0.7 * stale, "it answers what was just drawn, not what was there before");

	// Another pattern, a track that would not start, a mute.
	s.pattern(1);
	const auto still = s.steps(beta);
	check(s.dice() && s.steps(beta) == still && !data.isEdited(PatternId{0, 1, 1}), "Alpha draws its pattern 2, Beta stays on its first: it does not change");
	s.pattern(0);
	data.tracks[1].requested.store(false);
	check(s.dice() && s.steps(beta) == still, "a track that would not start with the others does not follow");
	data.tracks[1].requested.store(true);
	data.tracks[1].mute.store(true);
	check(s.dice() && s.steps(beta) != still, "a muted one does");
	data.tracks[1].mute.store(false);

	// In a chain, each once and in its turn.
	s.tell(2, {static_cast<int>(DrawMenu::Alone), DrawMenu::Other + 1, DrawMenu::Beside + DrawAlong, DrawMenu::Follow});
	check(itsTooltip().endsWith("follow it: Beta, Gamma"), "Gamma follows Beta, which follows Alpha");
	double along = 0.0;
	for (int turn = 0; turn < TURNS; ++turn)
	{
		s.dice();
		along += shared(s.strokes(gamma), s.strokes(beta)) / TURNS;
	}
	std::printf("    strokes of Gamma on those of Beta: %.0f %%\n", 100.0 * along);
	check(along > 0.6, "Gamma goes along with the new Beta");
	s.tell(0, {DrawMenu::Other + 2, DrawMenu::Follow});
	const auto g3 = s.steps(gamma);
	check(s.dice() && s.steps(gamma) != g3 && s.undo() && s.steps(gamma) == g3, "three that listen in a ring are drawn once each, in one step");
	s.tell(0, {static_cast<int>(DrawMenu::Alone), static_cast<int>(DrawMenu::Follow)});

	// Each draws what its own menu says.
	s.tell(1, {DrawMenu::What + DrawPitches});
	for (int i = 0; i < data.trackGrid(beta).count(); ++i) // a rhythm of one stroke would only have its key note
		data.steps(beta)[static_cast<std::size_t>(i)].gate.store(i % 3 == 0);
	const auto rhythm = s.strokes(beta);
	const auto b4 = s.steps(beta);
	bool others = false, same = true;
	for (int turn = 0; turn < TURNS; ++turn)
	{
		s.dice();
		others |= s.steps(beta) != b4;
		same &= s.strokes(beta) == rhythm;
	}
	check(others && same, "a follower set to its notes alone keeps its rhythm");
	s.tell(1, {DrawMenu::What + DrawAll});

	// All of them at once: the one that is listened to comes first, wherever it stands.
	s.tell(0, {DrawMenu::Other + 3, DrawMenu::Beside + DrawAlong});
	double first = 0.0;
	for (int turn = 0; turn < TURNS; ++turn)
	{
		press(*s.editor, "random_all");
		frames(*s.editor);
		first += shared(s.strokes(alpha), s.strokes(delta)) / TURNS;
	}
	std::printf("    strokes of Alpha on those of Delta, drawn together: %.0f %%\n", 100.0 * first);
	check(first > 0.6, "with every track drawn, Alpha goes along with the new Delta");
	s.tell(0, {static_cast<int>(DrawMenu::Alone)});

	// What cannot be drawn does not move, and who listens to it neither.
	const auto written = [&](PatternId id, bool drone, bool locked)
	{
		auto phrase = PhraseEdit::fromSteps(data.steps(id), data.trackGrid(id));
		phrase.notes = {{0.0, 1.0, 60, 0.8f}, {2.0, 1.0, 64, 0.8f}};
		phrase.enabled = true;
		phrase.drone = drone;
		phrase.locked[NOTE_LANE] = locked;
		data.phrases.set(id, phrase);
		frames(*s.editor);
	};
	for (const bool drone : {false, true})
	{
		written(beta, drone, !drone);
		const auto kept = data.phrases.get(beta);
		const auto after = s.steps(gamma);
		check(s.dice() && data.phrases.get(beta) == kept && s.steps(gamma) == after, drone ? "a drone does not follow, nor does its listener" : "a locked roll does not follow, nor does its listener");
	}

	// Notes that a hand wrote are asked for, by the name of their track.
	written(beta, false, false);
	const auto mine = data.phrases.get(beta)->notes;
	const auto a5 = s.steps(alpha);
	s.dice();
	auto *asked = question(*s.editor);
	const bool named_ = asked != nullptr && findVisible<juce::Label>(*asked, [](const auto &label) { return label.getText().contains("Beta") && !label.getText().contains("Alpha"); }) != nullptr;
	check(named_ && s.steps(alpha) == a5 && data.phrases.get(beta)->notes == mine, "the notes a hand wrote on Beta are asked for, by its name, before anything moves");
	check(answer(*s.editor, "Cancel") && s.steps(alpha) == a5 && data.phrases.get(beta)->notes == mine, "refused, nothing has changed, not even Alpha");
	s.dice();
	check(answer(*s.editor, "Replace") && s.steps(alpha) != a5 && data.phrases.get(beta)->notes != mine, "accepted, both are drawn");
	const auto dicedNotes = data.phrases.get(beta)->notes;
	check(s.dice() && question(*s.editor) == nullptr && data.phrases.get(beta)->notes != dicedNotes, "what the dice drew is drawn again without a question");
	s.undo();
	check(s.dice() && question(*s.editor) == nullptr, "after an undo too");
	auto touched = data.phrases.edit(beta);
	touched.notes.front().velocity = 0.33f;
	data.phrases.set(beta, touched);
	s.dice();
	check(answer(*s.editor, "Cancel"), "as soon as a hand has changed a note, it asks again");
	data.resetPattern(beta);
	frames(*s.editor);

	// A tanpura that plays by itself has nothing to draw.
	auto &state = s.processor->getAPVTS();
	set(state, "m2_geom", static_cast<float>(GEOM_STRING));
	set(state, "m2_exciter", static_cast<float>(ExciterPluck));
	set(state, "m2_string_set", static_cast<float>(Tanpura));
	set(state, "m2_tanpura_auto", 1.0f);
	frames(*s.editor);
	check(s.dice() && !data.isEdited(beta), "a tanpura that plays by itself does not follow");
	set(state, "m2_tanpura_auto", 0.0f);
	frames(*s.editor);

	// While the song plays: only what is heard.
	VirtualKeyboard song(*s.processor);
	song.settle(300);
	press(*s.editor, "Play");
	song.wait(0.3);
	frames(*s.editor);
	const auto heardBefore = s.steps(beta);
	check(data.hears(beta) && s.dice() && s.steps(beta) != heardBefore, "Beta is heard: it follows");
	s.pattern(1);
	const auto b6 = s.steps(beta);
	check(data.shown(0).pattern == 1 && s.dice() && s.steps(beta) == b6 && !data.isEdited(PatternId{0, 1, 1}), "Alpha draws its pattern 2 while Beta plays its first: Beta stays");
	s.module(1);
	s.pattern(1, 1); // it waits for its bar
	s.module(0);
	check(data.hears(beta) && s.dice() && !data.isEdited(PatternId{0, 1, 1}) && s.steps(beta) == b6, "nor does its pattern 2 move while it only waits");
	song.wait(2.2);
	frames(*s.editor);
	check(data.hears(PatternId{0, 1, 1}) && s.dice() && data.isEdited(PatternId{0, 1, 1}) && s.steps(beta) == b6, "once it is heard, it follows, and the first one is left alone");
	data.selectScene(1);
	frames(*s.editor);
	const auto two = s.steps({0, 1, 1});
	check(s.dice() && data.isEdited(PatternId{1, 0, 0}) && !data.isEdited(PatternId{1, 1, 0}) && s.steps({0, 1, 1}) == two, "a pattern drawn in another scene changes nobody in this one, nor there");
	press(*s.editor, "Play");
	song.wait(0.1);
	data.selectScene(0);
	s.pattern(0);
	s.module(1);
	s.pattern(0, 1);

	// Kept with the session.
	juce::MemoryBlock kept;
	s.processor->getStateInformation(kept);
	auto another = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-dice-ui"));
	juce::MemoryBlock blank;
	another->getStateInformation(blank);
	another->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
	const auto &its = another->getSequencerData();
	const bool there = its.tracks[1].draw.follows(0) && its.tracks[2].draw.follows(1) && !its.tracks[0].draw.follow.load();
	another->setStateInformation(blank.getData(), static_cast<int>(blank.getSize()));
	check(there && !its.tracks[1].draw.follow.load(), "who follows whom is kept with the session, and goes with it");

	std::printf("%s\n", failures == 0 ? "ALL PASSED" : "FAILED");
	return failures == 0 ? 0 : 1;
}
