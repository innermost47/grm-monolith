// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The dice as the artist plays them: as intense as Feel has the track, at rest and while the song plays, by the mouse
// and by pads. A project whose dice once threw by themselves opens with its notes.
#include "support/stage/SongStage.hpp"
#include "core/dice/DiceConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/rolls/PhraseEdit.h"
#include "core/modules/ParameterRegistry.h"
#include "widgets/shell/IconButton.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include <numeric>

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;
namespace mb = instrument::midibutton;

namespace
{
	constexpr float TEMPO = 240.0f;
	constexpr int THROWS = 240; // a mean within 2 %: 1.5 times the usual at 0.95
	constexpr int JOIN = 39, ALL = 40;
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

int main(int, char **)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Dice s;
	auto &data = s.data;
	auto &edits = s.processor->edits();
	auto &learn = s.processor->getMidiLearnManager();
	const auto blank = [&] { for (int t = 0; t < 4; ++t) data.resetPattern(Dice::of(t)); s.wait(0.03); };

	// By hand: as usual on a track that follows nobody, as intense as Feel stands on one that follows.
	check(named<IconButton>(*s.editor, "random_all") != nullptr && named<juce::Component>(*s.editor, "dice_auto") == nullptr && named<IconButton>(*s.editor, "m1_feel") != nullptr && named<IconButton>(*s.editor, "m1_dice_rides") == nullptr && named<juce::Component>(*s.editor, "wave_rest") == nullptr,
		  "a die for all, the Feel of each track, and nothing that throws by itself");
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

	// All together.
	blank();
	s.click("random_all");
	std::array<int, 4> many{};
	for (int t = 0; t < 4; ++t)
		many[static_cast<std::size_t>(t)] = s.notes(t);
	const int total = std::accumulate(many.begin(), many.end(), 0);
	std::printf("    %d notes in the bar for the four\n", total);
	check(total <= 40 && *std::min_element(many.begin(), many.end()) > 0, "one throw draws the four, and they leave each other room");
	const auto thrown = s.all();
	s.playing(true);
	s.wait(4.5);
	check(s.all() == thrown, "bar after bar, nothing changes by itself");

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
	check(!data.drawOf(1).joins.load() && !joinButton->getToggleState() && byHand && s.playedOn(1) == left, "switched off, the die of the sequencer does not touch it");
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
	const auto third = s.playedOn(2), first = s.playedOn(0);
	s.click("random_all");
	check(s.playedOn(2) != third && notesOf(data, Dice::of(3)) == mineBefore && s.playedOn(0) != first, "a track is drawn whether it follows or not, a roll written by hand keeps its notes");

	const auto before = s.all();
	s.click("random_all");
	edits.move(false);
	check(s.all() == before, "one undo takes the whole throw back");
	s.follows(0, false);
	s.playing(false);
	s.wait(0.2);

	// A pad on the die of the sequencer: the button shows it, with the window closed it still throws.
	auto *all = named<IconButton>(*s.editor, "random_all");
	if (all == nullptr)
		return 1;
	s.learn(mb::DiceAll, ALL);
	s.hit(ALL);
	s.wait(0.05);
	check(s.all() != before, "a pad throws them all");
	s.editor.reset();
	const auto shut = s.all();
	s.hit(ALL);
	check(s.all() != shut, "with the window closed too");
	s.open();
	s.wait(0.1);

	// The session.
	s.follows(1, true);
	s.stands(1, 0.8f);
	juce::MemoryBlock saved;
	s.processor->getStateInformation(saved);
	auto other = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-auto-dice"));
	other->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	const auto value = [&](const juce::String &id) { return other->getAPVTS().getRawParameterValue(id)->load(); };
	check(value(juce::String("m2_") + feel::ON) == 1.0f && std::abs(value(juce::String("m2_") + feel::MIDDLE_ID) - 0.8f) < 0.01f, "a session keeps where Feel stands");

	// As it was saved when dice threw by themselves.
	const std::unique_ptr<juce::XmlElement> old(data.toXml());
	const auto written = old->toString();
	old->setAttribute("diceAuto", true);
	old->setAttribute("diceEvery", 2);
	data.fromXml(*old);
	const auto opened = s.all();
	s.playing(true);
	s.wait(4.5);
	const std::unique_ptr<juce::XmlElement> after(data.toXml());
	check(s.all() == opened && after->toString() == written, "a project whose dice threw by themselves opens with its notes, and nothing draws over them");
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
