// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The dice as the composer plays them: as intense as Feel has the track, by hand or by themselves, at rest and while the song plays, by
// the mouse and by pads.
#include "support/SongStage.hpp"
#include "core/DiceConstants.hpp"
#include "core/FeelConstants.hpp"
#include "core/PhraseEdit.h"
#include "core/ParameterRegistry.h"
#include "widgets/DiceDeck.h"
#include "widgets/TrackLane.h"
#include <set>

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;
namespace mb = instrument::midibutton;

namespace
{
	constexpr float TEMPO = 240.0f;
	constexpr double BAR = 1.0; // s
	constexpr int THROWS = 240; // a mean within 2 %: 1.5 times the usual at 0.95
	constexpr int AUTO = 36, JOIN = 39;
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Dice : SongStage
	{
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();

		Dice()
		{
			data.bpm.store(TEMPO);
			for (int m = 0; m < 4; ++m)
				set(state, "m" + juce::String(m + 1) + "_geom", static_cast<float>(GEOM_STRING));
			for (int m = 0; m < 4; ++m)
				set(state, "m" + juce::String(m + 1) + "_power", 1.0f);
			processor->viewState().module.store(0);
			wait(0.1);
		}
		static PatternId of(int track) { return {0, track, 0}; }
		std::vector<PhraseNote> playedOn(int track) const // by its steps, or its roll
		{
			if (data.phrases.enabled(of(track)))
				return notesOf(data, of(track));
			const auto grid = data.trackGrid(of(track));
			const auto notes = PhraseEdit::notesOf(std::as_const(data).steps(of(track)), grid, grid.sceneQuarters());
			return {notes.begin(), notes.end()};
		}
		int notes(int track) const
		{
			return static_cast<int>(playedOn(track).size());
		}
		void click(const char *name) { press(*editor, name); wait(0.03); }
		void dice() { click("m1_pattern_dice"); }
		// Where Feel stands on a track with nobody to follow: at its middle.
		void stands(int track, float effort)
		{
			set(state, "m" + juce::String(track + 1) + "_" + feel::MIDDLE_ID, effort);
			wait(0.15);
		}
		void follows(int track, bool on)
		{
			set(state, "m" + juce::String(track + 1) + "_" + feel::ON, on ? 1.0f : 0.0f);
			wait(0.15);
		}
		double intensity(int track) const { return processor->diceHand().intensity(track); }
		double mean(int throws)
		{
			double all = 0.0;
			for (int i = 0; i < throws; ++i)
			{
				dice();
				all += notes(0);
			}
			return all / throws;
		}
		std::array<std::vector<PhraseNote>, 4> all() const { return {playedOn(0), playedOn(1), playedOn(2), playedOn(3)}; }
	};
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Dice s;
	auto &data = s.data;
	auto &edits = s.processor->edits();
	auto &learn = s.processor->getMidiLearnManager();
	const auto blank = [&] { for (int t = 0; t < 4; ++t) data.resetPattern(Dice::of(t)); s.wait(0.03); };

	// By hand: as usual on a track that follows nobody, as intense as Feel stands on one that follows.
	check(named<IconButton>(*s.editor, "dice_auto") != nullptr && named<IconButton>(*s.editor, "m1_feel") != nullptr && named<IconButton>(*s.editor, "m1_dice_rides") == nullptr && named<juce::Component>(*s.editor, "wave_rest") == nullptr,
		  "a die, dice that play by themselves, the Feel of each track, and no wave");
	s.stands(0, 0.95f);
	check(s.intensity(0) == 0.5, "a track that follows nobody is drawn as usual");
	const double usual = s.mean(THROWS);
	const auto ear = [&]
	{
		auto *one = named<IconButton>(*s.editor, "m1_feel");
		const bool hit = one != nullptr && clickWindow(*one, one->getLocalBounds().getCentre().toFloat(), 1);
		s.wait(0.15);
		return hit && one->getToggleState();
	};
	check(ear() && s.intensity(0) == 0.5, "and so is one that follows, while nothing plays");
	s.playing(true);
	s.wait(0.5);
	const auto still = s.all();
	std::array<double, 2> count{};
	std::array<double, 2> stood{};
	for (int i = 0; i < 2; ++i)
	{
		s.stands(0, i == 0 ? 0.05f : 0.95f);
		if (i == 0)
			check(s.all() == still, "turning Feel does not move what is written");
		stood[static_cast<std::size_t>(i)] = s.intensity(0);
		count[static_cast<std::size_t>(i)] = s.mean(THROWS);
	}
	std::printf("    at %.2f %.1f notes a bar, as usual %.1f, at %.2f %.1f\n", stood[0], count[0], usual, stood[1], count[1]);
	check(stood[0] < 0.1 && stood[1] > 0.9 && count[0] < 0.6 * usual && count[1] > 1.3 * usual, "the higher Feel stands, the more the next throw plays");

	// A hundred throws, strong then calm: the melody stays in its octave. One throw of two notes may stand anywhere, twenty in a row tell
	// where it lives: a register that drifts takes them away by an octave.
	std::array<double, 5> lives{};
	for (int i = 0; i < 100; ++i)
	{
		if (i % 10 == 0)
			s.stands(0, i % 20 < 10 ? 0.98f : 0.02f);
		s.dice();
		double middle = 0.0;
		for (const auto &one : s.playedOn(0))
			middle += static_cast<double>(one.note) / s.notes(0);
		lives[static_cast<std::size_t>(i / 20)] += middle / 20.0;
	}
	std::printf("    its middle note, twenty by twenty: %.1f, %.1f, %.1f, %.1f, %.1f\n", lives[0], lives[1], lives[2], lives[3], lives[4]);
	check(std::all_of(lives.begin(), lives.end(), [](double middle) { return std::abs(middle - 60.0) < 7.0; }), "a hundred throws, strong and calm, do not take it out of its register");
	s.stands(0, 0.5f);
	check(!ear() && s.intensity(0) == 0.5, "it stops following: as usual again");
	s.playing(false);
	s.wait(0.2);

	// By themselves.
	blank();
	data.diceEvery.store(2);
	s.click("dice_auto");
	bool filled = true;
	for (int t = 0; t < 4; ++t)
		filled &= s.notes(t) > 0;
	check(data.diceAuto.load() && filled, "everyone goes, and has something to play at once");
	if (argc > 1)
		preview(*s.editor, argv[1]);
	const auto opening = s.all();
	s.wait(3.0 * BAR);
	check(s.all() == opening, "at rest they wait");
	s.playing(true);
	std::vector<int> changes; // tracks, at each bar
	bool midway = true;
	auto last = s.all();
	for (int bar = 0; bar < 16; ++bar)
	{
		while (data.currentStep.load() < 2 || data.currentStep.load() > 12)
			s.wait(0.02);
		const auto now = s.all();
		int moved = 0;
		for (std::size_t t = 0; t < 4; ++t)
			moved += now[t] != last[t] ? 1 : 0;
		changes.push_back(moved);
		while (data.currentStep.load() < 13)
			s.wait(0.02);
		midway &= s.all() == now;
		last = now;
	}
	std::printf("    tracks that change, bar after bar:");
	int turns = 0, most = 0;
	bool twice = false;
	for (std::size_t i = 0; i < changes.size(); ++i)
	{
		std::printf(" %d", changes[i]);
		turns += changes[i] > 0 ? 1 : 0;
		most = juce::jmax(most, changes[i]);
		twice |= i > 0 && changes[i] > 0 && changes[i - 1] > 0;
	}
	std::printf("\n");
	check(turns >= 6 && turns <= 8 && !twice && most <= 2 && midway, "while it plays, half of the tracks change every other bar, as their loop turns, never two bars in a row");
	std::array<int, 4> many{};
	int total = 0;
	for (int t = 0; t < 4; ++t)
		total += many[static_cast<std::size_t>(t)] = s.notes(t);
	std::printf("    %d notes in the bar for the four\n", total);
	check(total <= 40 && *std::min_element(many.begin(), many.end()) > 0, "the four leave each other room");

	// A track that leaves the dice of the sequencer: neither they nor its pad touch it, its own die still does.
	s.click("Unfold tracks");
	auto *joinButton = named<IconButton>(*s.editor, "m2_dice_joins");
	check(joinButton != nullptr && joinButton->getToggleState() && named<IconButton>(*s.editor, "m1_dice_joins") != nullptr, "each track has its button, lit: it follows");
	if (joinButton == nullptr)
		return 1;
	s.click("m2_dice_joins");
	s.wait(0.05);
	const auto left = s.playedOn(1), with = s.playedOn(0);
	s.click("random_all");
	s.click("random_all");
	const bool byHand = s.playedOn(1) == left && s.playedOn(0) != with;
	s.wait(5.0 * BAR);
	check(!data.drawOf(1).joins.load() && !joinButton->getToggleState() && byHand && s.playedOn(1) == left, "switched off, neither the die of the sequencer nor the dice by themselves touch it");
	s.click("m2_pattern_dice");
	check(s.playedOn(1) != left, "its own die still does");
	s.learn(mb::Join + 1, JOIN);
	s.hit(JOIN);
	const bool back = data.drawOf(1).joins.load();
	s.hit(JOIN);
	check(back && !data.drawOf(1).joins.load(), "a pad switches it, on and off");
	s.hit(JOIN);

	// Whether they follow Feel or not, all are thrown; a roll that a hand wrote is only heard.
	s.follows(0, true);
	Phrase mine;
	mine.enabled = true;
	mine.length = mine.loopEnd = 4.0;
	mine.notes.push_back({0.0, 1.0, 60, 0.8f});
	data.phrases.set(Dice::of(3), mine);
	const auto mineBefore = notesOf(data, Dice::of(3));
	const auto third2 = s.playedOn(2), first = s.playedOn(0);
	s.wait(5.0 * BAR);
	check(s.playedOn(2) != third2 && notesOf(data, Dice::of(3)) == mineBefore && s.playedOn(0) != first, "a track goes on whether it follows or not, a roll written by hand keeps its notes");

	// An undo takes the series back and stops them; so does the window closed change nothing.
	edits.move(false);
	const auto undone = s.all();
	s.wait(3.0 * BAR);
	check(!data.diceAuto.load() && s.all() == undone, "an undo stops them");
	s.follows(0, false);
	s.playing(false);
	s.wait(0.2);
	auto *automatic = named<IconButton>(*s.editor, "dice_auto");
	bool opened = false;
	const auto inspect = [&] { opened = juce::ModalComponentManager::getInstance()->getNumModalComponents() > 0; };
	check(automatic && clickWindow(*automatic, automatic->getLocalBounds().getCentre().toFloat(), 1, juce::ModifierKeys::rightButtonModifier, inspect) && opened, "right-click opens the automatic dice menu");
	juce::PopupMenu::dismissAllActiveMenus();
	s.wait(0.05);
	if (!automatic)
		return 1;
	check(s.chooseMidi(*automatic, mb::DiceAuto, "Learn as Trigger"), "the first menu offers Trigger");
	s.hit(AUTO);
	check(s.buttons.triggers(mb::DiceAuto) && !data.diceAuto.load(), "learning does not start the dice");
	s.hands.down(AUTO);
	s.wait(0.05);
	const bool follows = data.diceAuto.load();
	s.hands.up(AUTO);
	s.wait(0.05);
	check(follows && !data.diceAuto.load(), "the first real hit already follows the pad");
	check(s.chooseMidi(*automatic, mb::DiceAuto, "Reassign"), "reassign is available");
	s.hit(AUTO + 1);
	check(s.buttons.triggers(mb::DiceAuto), "a new pad keeps Trigger");
	s.buttons.forget(mb::DiceAuto);
	check(s.chooseMidi(*automatic, mb::DiceAuto, "Learn as Trigger", true), "the last mode stays checked after forgetting");
	s.hit(AUTO);
	check(s.chooseMidi(*automatic, mb::DiceAuto, "Latch") && !s.buttons.triggers(mb::DiceAuto), "Latch keeps the pad for playback");
	s.editor.reset();
	s.playing(false);
	data.isPlaying.store(true);
	s.hit(AUTO);
	const bool lit = data.diceAuto.load();
	const auto closed = s.all();
	s.wait(3.5 * BAR);
	check(lit && s.all() != closed, "a pad starts them, with the window closed");
	s.hit(AUTO);
	check(!data.diceAuto.load(), "and stops them");
	s.trigger(mb::DiceAuto, true);
	s.hands.down(AUTO);
	s.wait(0.1);
	const bool held = data.diceAuto.load();
	s.hands.up(AUTO);
	s.wait(0.1);
	check(held && !data.diceAuto.load(), "as a trigger, while it is held");
	data.isPlaying.store(false);
	s.wait(0.2);
	s.open();
	s.wait(0.1);

	// A take is never written over.
	s.trigger(mb::DiceAuto, false);
	data.diceAuto.store(true);
	s.click("Record");
	const auto taking = s.all();
	s.wait(3.5 * BAR);
	const bool waits = s.processor->take().isOn() && s.all() == taking;
	s.click("Record");
	check(waits, "during a take they wait");
	data.diceAuto.store(false);
	s.playing(false);

	// A roll of the hand goes on from its own notes: their place, their chord.
	blank();
	Phrase hand;
	hand.enabled = hand.chords = true;
	hand.length = hand.loopEnd = 4.0;
	for (const auto &[at, note] : {std::pair{0.04, 60}, {0.05, 63}, {0.05, 67}, {1.03, 65}, {2.02, 67}, {3.0, 60}})
		hand.notes.push_back({at, 0.9, note, 0.7f});
	data.phrases.set(Dice::of(0), hand);
	s.wait(0.1);
	data.diceAuto.store(true);
	s.wait(0.1);
	constexpr int HANDS = 60;
	int kept = 0;
	for (int i = 0; i < HANDS; ++i)
	{
		data.phrases.set(Dice::of(0), hand);
		s.dice();
		for (const auto &one : notesOf(data, Dice::of(0)))
			kept += std::any_of(hand.notes.begin(), hand.notes.end(), [&](const auto &was) { return was.start == one.start && was.note == one.note; }) ? 1 : 0;
	}
	std::printf("    %.1f of its 6 notes stay as they were played\n", kept / static_cast<double>(HANDS));
	check(kept >= HANDS, // one in a throw: a new draw keeps 0.1
		  "once the dice play by themselves, its die goes on from the notes that were played by hand");

	// The session.
	s.follows(1, true);
	s.stands(1, 0.8f);
	data.diceEvery.store(8);
	data.diceAuto.store(true);
	juce::MemoryBlock saved;
	s.processor->getStateInformation(saved);
	auto other = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-auto-dice"));
	other->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	const auto value = [&](const juce::String &id) { return other->getAPVTS().getRawParameterValue(id)->load(); };
	check(value(juce::String("m2_") + feel::ON) == 1.0f && std::abs(value(juce::String("m2_") + feel::MIDDLE_ID) - 0.8f) < 0.01f && other->getSequencerData().diceEvery.load() == 8 &&
		other->getSequencerData().diceAuto.load(), "a session keeps where Feel stands, the interval and the enabled automatic dice");

	const auto untouched = other->getSequencerData().toXml(true)->toString();
	s.wait(0.3);
	check(other->getSequencerData().diceAuto && other->getSequencerData().toXml(true)->toString() == untouched,
		  "reopening the project arms the dice without rewriting any pattern at rest");
	data.diceAuto.store(false);
	s.playing(false);
	s.wait(0.3);
	auto &lane = *named<TrackLane>(*s.editor, "m1_track");
	auto *redrawn = new Redrawn(lane);
	lane.setCachedComponentImage(redrawn);
	const auto pulse = [&](const char *name, int action, int pad)
	{
		auto *button = named<IconButton>(*s.editor, name);
		check(button && button->isShowing(), name);
		if (!button)
			return;
		clickWindow(*button, button->getLocalBounds().toFloat().getCentre(), 1);
		check(button->flashLevel() > 0 && !button->getToggleState(), "one click flashes without latching");
		s.wait(0.3);
		s.learn(action, pad);
		check(button->flashLevel() == 0, "learning does not flash");
		redrawn->full = 0;
		s.hands.down(pad);
		s.wait(0.04);
		check(button->flashLevel() > 0, "a learned pad flashes its button");
		check(redrawn->full > 0, "a learned pad refreshes the notes at rest");
		s.wait(0.3);
		check(button->flashLevel() == 0, "holding the pad does not prolong the flash");
		s.hands.up(pad);
		s.wait(0.04);
		check(button->flashLevel() == 0, "release does not flash");
	};
	pulse("m1_pattern_dice", mb::Dice, 85);
	pulse("random_all", mb::DiceAll, 86);
	lane.setCachedComponentImage(nullptr);

	std::printf("%d failure(s)\n", failures);
	return failures;
}
