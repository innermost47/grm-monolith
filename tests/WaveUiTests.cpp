// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// How intense the dice are (DICE-INTENSITY), as the composer plays them: a knob on each track, a wave they share, dice that throw by
// themselves, at rest and while the song plays, by the mouse and by pads.
#include "support/SongStage.hpp"
#include "core/DiceConstants.hpp"
#include "core/PhraseEdit.h"
#include "core/ParameterRegistry.h"
#include "widgets/DiceDeck.h"
#include "widgets/ParamRange.h"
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
	constexpr int AUTO = 36, REST = 38, KNOB_CC = 21, WAVE_CC = 22;
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Dice : SongStage
	{
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		DiceWave &wave = processor->diceWave();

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
		void knob(int track, float value) { set(state, "m" + juce::String(track + 1) + "_" + dice::INTENSITY_ID, value); }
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

	// By hand.
	auto *knob = findVisible<ParamRange>(*s.editor, [](const auto &one) { return one.getName().startsWith("m1_"); });
	auto *length = findVisible<ParamKnob>(*s.editor, [](const auto &one) { return one.getParameterId() == dice::WAVE_ID; });
	check(knob != nullptr && length != nullptr && named<IconButton>(*s.editor, "dice_auto") != nullptr && named<IconButton>(*s.editor, "m1_dice_rides") != nullptr, "each track has its knob, the sequencer the length of the wave");
	if (knob == nullptr || length == nullptr)
		return 1;
	const auto still = s.all();
	check(!knob->getLow().isVisible(), "off the wave, there is no lowest");
	pullMouse(knob->getHigh().getSlider(), {0.0f, -200.0f});
	s.wait(0.03);
	const float turned = s.state.getRawParameterValue(juce::String("m1_") + dice::INTENSITY_ID)->load();
	check(turned > 0.7f && s.all() == still, "the mouse turns it, and what is written does not move");
	std::array<double, 3> count{};
	for (int i = 0; i < 3; ++i)
	{
		s.knob(0, 0.5f * static_cast<float>(i));
		count[static_cast<std::size_t>(i)] = s.mean(60);
	}
	std::printf("    %.1f, %.1f, %.1f notes a bar\n", count[0], count[1], count[2]);
	check(count[0] < 0.6 * count[1] && count[2] > 1.4 * count[1], "the higher it stands, the more the next throw plays");
	const auto &defs = ParameterRegistry::definitions();
	learn.startLearn(static_cast<int>(std::find_if(defs.begin(), defs.end(), [](const ParamDef &one) { return one.id == std::string("m1_") + dice::INTENSITY_ID; }) - defs.begin()));
	s.turn(KNOB_CC, 10);
	s.turn(KNOB_CC, 127);
	s.wait(0.05);
	const bool top = s.state.getRawParameterValue(juce::String("m1_") + dice::INTENSITY_ID)->load() > 0.95f;
	s.turn(KNOB_CC, 0);
	s.wait(0.05);
	check(top && s.state.getRawParameterValue(juce::String("m1_") + dice::INTENSITY_ID)->load() < 0.05f, "a controller learns it");

	// A hundred throws, strong then calm: the melody stays in its octave. One throw of two notes may stand anywhere, twenty in a row tell
	// where it lives: a register that drifts takes them away by an octave.
	std::array<double, 5> lives{};
	for (int i = 0; i < 100; ++i)
	{
		s.knob(0, i % 20 < 10 ? 1.0f : 0.0f);
		s.dice();
		double middle = 0.0;
		for (const auto &one : s.playedOn(0))
			middle += static_cast<double>(one.note) / s.notes(0);
		lives[static_cast<std::size_t>(i / 20)] += middle / 20.0;
	}
	std::printf("    its middle note, twenty by twenty: %.1f, %.1f, %.1f, %.1f, %.1f\n", lives[0], lives[1], lives[2], lives[3], lives[4]);
	check(std::all_of(lives.begin(), lives.end(), [](double middle) { return std::abs(middle - 60.0) < 7.0; }), "a hundred throws, strong and calm, do not take it out of its register");

	// The wave, by hand and at rest.
	blank();
	s.knob(0, 1.0f);
	s.click("m1_dice_rides");
	check(data.drawOf(0).wave.load(), "its button takes a track on the wave");
	std::vector<double> rise;
	std::vector<int> played;
	double keeps = 0.0;
	for (int i = 0; i < 8; ++i)
	{
		const auto before = s.playedOn(0);
		s.dice();
		rise.push_back(s.wave.intensity(0));
		played.push_back(s.notes(0));
		const auto after = s.playedOn(0);
		const auto same = std::count_if(before.begin(), before.end(), [&after](const auto &was) { return std::any_of(after.begin(), after.end(), [&was](const auto &one) { return one.start == was.start && one.note == was.note; }); });
		keeps += before.empty() ? 0.0 : static_cast<double>(same) / static_cast<double>(juce::jmin(before.size(), after.size())) / 7.0;
	}
	for (std::size_t i = 0; i < rise.size(); ++i)
		std::printf("    %.2f: %d notes\n", rise[i], played[i]);
	check(std::is_sorted(rise.begin(), rise.begin() + 6) && rise[5] > 0.7 && rise[7] < 0.3 && rise[0] < 0.2, "throw after throw it rises, then comes down");
	check(*std::max_element(played.begin() + 3, played.end()) >= juce::jmin(played.front(), played.back()) + 3 && keeps > 0.6, "the notes follow, and most of them stay from one throw to the next");
	const double end = s.wave.intensity(0);
	s.dice();
	s.dice();
	s.dice();
	s.dice();
	s.dice();
	s.dice();
	check(end < 0.3 && s.wave.intensity(0) > rise[5], "the next wave goes higher");
	const double there = s.wave.intensity(0);
	set(s.state, dice::WAVE_ID, 32.0f);
	s.wait(0.03);
	check(std::abs(s.wave.intensity(0) - there) < 1e-6, "another length does not move the wave");
	set(s.state, dice::WAVE_ID, 8.0f);

	// Back to its start: the button, then the next throw is calm and goes on.
	s.click("wave_rest");
	const auto full = s.playedOn(0);
	check(s.wave.intensity(0) < 0.2 && s.all()[0] == full, "a click takes the wave back to its start, the notes stay");
	s.dice();
	check(s.wave.intensity(0) < 0.2, "the next throw is the calm one");
	for (int i = 0; i < 4; ++i)
		s.dice();
	s.learn(mb::WaveRest, REST);
	const double high = s.wave.intensity(0);
	s.hit(REST);
	check(high > 0.4 && s.wave.intensity(0) < 0.2, "a pad does it too");

	// How low it goes, to the mouse, and never above the other knob.
	auto &lowest = knob->getLow();
	const auto under = [knob](float share) { return knob->getComponentAt(juce::roundToInt(0.5f * static_cast<float>(knob->getWidth())), juce::roundToInt(share * static_cast<float>(knob->getHeight() - 1))); };
	check(lowest.isVisible() && under(0.9f) == &lowest.getSlider() && under(0.1f) == &knob->getHigh().getSlider(), "a track on the wave has its lowest too, and the hand takes the nearest end");
	pullMouse(lowest.getSlider(), {0.0f, -20.0f});
	s.wait(0.03);
	const double floor = s.state.getRawParameterValue(juce::String("m1_") + dice::FLOOR_ID)->load();
	check(floor > 0.2 && std::abs(s.wave.intensity(0) - floor) < 1e-6, "the mouse lifts it, and the wave at rest stands there");
	s.dice();
	s.dice();
	s.dice();
	s.dice();
	check(s.wave.intensity(0) > floor && s.wave.intensity(0) < 1.0, "from there it still rises");
	s.knob(0, 0.5f * static_cast<float>(floor));
	check(std::abs(s.wave.intensity(0) - 0.5 * floor) < 1e-6, "under it, the highest decides alone");
	pullMouse(lowest.getSlider(), {0.0f, -200.0f});
	s.wait(0.03);
	check(std::abs(lowest.value() - knob->getHigh().value()) < 1e-6, "the lowest is never pulled over the highest");
	s.knob(0, 1.0f);
	s.click("m1_dice_rides");
	s.wait(0.05);
	check(!lowest.isVisible() && std::abs(s.wave.intensity(0) - 1.0) < 1e-6, "off the wave it does nothing, and is out of sight");
	s.click("m1_dice_rides");
	set(s.state, juce::String("m1_") + dice::FLOOR_ID, dice::USUAL_FLOOR);
	s.hit(REST);

	// Together, one notch; a stop, with the option and without.
	for (int t = 1; t < 4; ++t)
		data.drawOf(t).wave.store(true);
	s.click("random_all");
	const double notch = s.wave.intensity(0);
	s.click("random_all");
	s.click("random_all");
	const double third = s.wave.intensity(0);
	check(std::abs(third - rise[2]) < 1e-6 && notch < 0.2, "four tracks thrown together go one notch on");
	s.playing(true);
	s.wait(0.5);
	check(std::abs(s.wave.intensity(0) - third) < 1e-6, "playing alone does not move it");
	s.playing(false);
	s.wait(0.2);
	check(s.wave.intensity(0) < 0.2, "a stop takes it back to its start");
	data.waveStops.store(false);
	s.click("random_all");
	s.click("random_all");
	s.click("random_all");
	s.playing(true);
	s.wait(0.5);
	s.playing(false);
	s.wait(0.2);
	check(std::abs(s.wave.intensity(0) - third) < 1e-6, "without the option, it waits where it was");
	data.waveStops.store(true);
	s.click("wave_rest");

	// By themselves.
	blank();
	for (int t = 0; t < SEQ_TRACKS; ++t)
		data.drawOf(t).wave.store(false);
	data.diceEvery.store(2);
	s.click("dice_auto");
	bool ride = true, filled = true;
	for (int t = 0; t < 4; ++t)
	{
		ride &= data.drawOf(t).wave.load();
		filled &= s.notes(t) > 0;
	}
	check(data.diceAuto.load() && ride && filled, "with nobody on the wave everyone goes, and has something to play at once");
	if (argc > 1)
		preview(*s.editor, argv[1]);
	const auto opening = s.all();
	s.wait(3.0 * BAR);
	check(s.all() == opening, "at rest they wait");
	s.playing(true);
	std::vector<int> changes; // tracks, at each bar
	bool midway = true;
	double top2 = 0.0;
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
		top2 = juce::jmax(top2, s.wave.intensity(0));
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
	check(top2 > 0.5, "and the wave rises by itself");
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
	s.learn(mb::Join + 1, REST + 1);
	s.hit(REST + 1);
	const bool back = data.drawOf(1).joins.load();
	s.hit(REST + 1);
	check(back && !data.drawOf(1).joins.load(), "a pad switches it, on and off");
	s.hit(REST + 1);

	// What does not ride is thrown too, at the intensity of its knob; a roll that a hand wrote is only heard.
	data.drawOf(2).wave.store(false);
	Phrase mine;
	mine.enabled = true;
	mine.length = mine.loopEnd = 4.0;
	mine.notes.push_back({0.0, 1.0, 60, 0.8f});
	data.phrases.set(Dice::of(3), mine);
	data.drawOf(3).wave.store(false);
	const auto mineBefore = notesOf(data, Dice::of(3));
	const auto third2 = s.playedOn(2), first = s.playedOn(0);
	s.wait(5.0 * BAR);
	check(s.playedOn(2) != third2 && notesOf(data, Dice::of(3)) == mineBefore && s.playedOn(0) != first, "a track off the wave goes on with the others, a roll written by hand keeps its notes");

	// An undo takes the series back and stops them; so does the window closed change nothing.
	edits.move(false);
	const auto undone = s.all();
	s.wait(3.0 * BAR);
	check(!data.diceAuto.load() && s.all() == undone, "an undo stops them");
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
	for (int t = 1; t < 4; ++t)
		data.drawOf(t).wave.store(false);
	data.drawOf(0).wave.store(true);
	s.click("wave_rest");
	s.wait(0.1);
	int kept = 0;
	for (int i = 0; i < 10; ++i)
	{
		data.phrases.set(Dice::of(0), hand);
		s.dice();
		for (const auto &one : notesOf(data, Dice::of(0)))
			kept += std::any_of(hand.notes.begin(), hand.notes.end(), [&](const auto &was) { return was.start == one.start && was.note == one.note; }) ? 1 : 0;
	}
	std::printf("    %.1f of its 6 notes stay as they were played\n", kept / 10.0);
	check(kept >= 25, "a roll played by hand goes on from its own notes");

	// The session.
	set(s.state, dice::WAVE_ID, 12.0f);
	s.knob(1, 0.8f);
	data.diceEvery.store(8);
	data.diceAuto.store(true);
	juce::MemoryBlock saved;
	s.processor->getStateInformation(saved);
	auto other = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-wave-ui"));
	other->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
	const auto value = [&](const juce::String &id) { return other->getAPVTS().getRawParameterValue(id)->load(); };
	check(std::abs(value(dice::WAVE_ID) - 12.0f) < 0.01f && std::abs(value(juce::String("m2_") + dice::INTENSITY_ID) - 0.8f) < 0.01f && other->getSequencerData().diceEvery.load() == 8 && other->getSequencerData().drawOf(0).wave.load() &&
		other->getSequencerData().diceAuto.load(), "a session keeps the wave, interval and enabled automatic dice");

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
