// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A flute is written as it is played: the fingers, and under them the breath and the lips.
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/projects/PresetManager.h"
#include "core/rolls/BreathMarks.h"
#include "core/rolls/SoundRolls.h"
#include "core/winds/Flutes.h"
#include "core/winds/BreathKnobs.hpp"
#include "widgets/gestures/CurveRack.h"
#include "widgets/rolls/RollCard.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/rolls/phrase/PhraseAir.h"
#include "widgets/rolls/phrase/PhraseAirHead.h"
#include "widgets/rolls/phrase/PhraseCurve.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "core/winds/BreathBrush.h"

using namespace grmtest;
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr int NOTE = 67;
	constexpr double HZ = 391.995;
	int failures = 0;

	void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	struct Studio
	{
		explicit Studio(const juce::String &sound = "Bansuri")
		{
			openAside(*editor);
			editor->setSize(1500, 940);
			showView(*processor, *editor, MainView::Overview);
			loadInstrument(*processor, sound);
			for (const auto &[id, value] : {std::pair{"m1_feel", 0.0f}, {"m1_breathing", 0.0f}, {"m1_blow_vibrato", 0.0f}, {"m1_blow_leap", 0.0f}, {"coup_room_on", 0.0f}})
				set(processor->getAPVTS(), id, value);
			frames(*editor);
		}
		SequencerData &data() { return processor->getSequencerData(); }
		Phrase phrase() { return data().phrases.edit(data().shown(0)); }
		void write(Phrase now)
		{
			data().phrases.set(data().shown(0), std::move(now));
			frames(*editor);
		}
		PhraseCurve *board(int lane)
		{
			return findVisible<PhraseCurve>(*editor, [&](const PhraseCurve &c) { return c.getTarget() == lane && c.isShowing(); });
		}
		void lockBreaths()
		{
			auto *lock = named<juce::Button>(*editor, "Lock the breaths");
			const auto middle = lock->getLocalBounds().getCentre().toFloat();
			dragMouse(*lock, middle, middle);
			frames(*editor);
		}
		// The bodies are solved by another thread.
		void until(const std::function<bool()> &there)
		{
			for (int i = 0; i < 200 && !there(); ++i)
			{
				juce::Thread::sleep(10);
				frames(*editor);
			}
		}
		PhraseAir *air() { return findVisible<PhraseAir>(*editor, [](const PhraseAir &a) { return a.isShowing(); }); }
		juce::Point<float> at(PhraseCurve &c, double time, float travel) { return {c.x(time), c.getFrame().y(travel)}; }
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-flute-roll"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
	};

	void written()
	{
		Studio s;
		check(s.data().rollOf(s.data().shown(0)) == RollKind::Flute, "a flute brings its roll");
		check(enterRoll(*s.editor, 0, "Flute roll") && s.board(BREATH_LANE) && s.board(LIPS_LANE), "the breath and the lips are below the fingers, with nothing to look for");
		Phrase phrase = s.phrase();
		phrase.length = phrase.loopEnd = 8.0;
		phrase.notes = {{0.0, 2.0, NOTE, 0.6f}, {2.0, 2.0, NOTE + 2, 0.6f}, {4.0, 3.0, NOTE, 0.6f}};
		s.write(phrase);
		auto *breath = s.board(BREATH_LANE);
		if (breath == nullptr)
			return check(false, "no board");
		dragMouse(*breath, s.at(*breath, 0.0, 0.5f), s.at(*breath, 3.0, 0.86f));
		frames(*s.editor);
		const auto drawn = s.phrase();
		check(drawn.curve(BREATH_LANE).size() >= 2 && std::abs(Phrase::valueAt(drawn.curve(BREATH_LANE), 1.5, false) - 0.68f) < 0.04f && drawn.notes == phrase.notes, "a stroke in it is a breath, and no note moves");
		s.processor->edits().move(false);
		frames(*s.editor);
		const bool gone = s.phrase().curve(BREATH_LANE).empty();
		s.processor->edits().move(true);
		frames(*s.editor);
		check(gone && s.phrase().curve(BREATH_LANE) == drawn.curve(BREATH_LANE), "undone and done again");
		auto *lips = s.board(LIPS_LANE);
		dragMouse(*lips, s.at(*lips, 4.0, 0.3f), s.at(*lips, 6.5, 0.8f));
		frames(*s.editor);
		check(!s.phrase().curve(LIPS_LANE).empty() && s.phrase().curve(BREATH_LANE) == drawn.curve(BREATH_LANE), "the lips have their own");
		auto shown = s.phrase();
		shown.curve(BREATH_LANE) = {{0.0, 0.5f}, {1.5, 0.56f}, {2.0, 0.84f}, {3.6, 0.9f}, {4.2, 0.55f}, {6.0, 0.45f}, {7.0, 0.1f}};
		s.write(shown);
		frames(*s.editor, 20);
		preview(*s.editor, "flute-roll.png");

		// The same sound in another roll: its curves are still heard, and still shown.
		press(*s.editor, "Roll");
		frames(*s.editor);
		preview(*s.editor, "flute-roll-cards.png");
		check(press(*s.editor, "Use Piano roll") && s.board(BREATH_LANE) != nullptr && s.phrase().notes == shown.notes && s.phrase().curves == shown.curves, "in a piano roll they stay in sight, with every note");
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		Studio back;
		back.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		frames(*back.editor);
		check(back.phrase().curves == shown.curves && back.phrase().notes == shown.notes, "saved and opened again, they are there");
		for (const auto &[w, h] : {std::pair{1000, 640}, {1100, 700}, {2000, 1100}})
		{
			s.editor->setSize(w, h);
			frames(*s.editor);
			auto *board = s.board(BREATH_LANE);
			check(board != nullptr && board->getWidth() > 300, "it fits in a window of any size");
		}
	}

	void refused()
	{
		Studio s("Sitar");
		enterRoll(*s.editor, 0);
		press(*s.editor, "Roll");
		frames(*s.editor);
		auto *use = findVisible<juce::TextButton>(*s.editor, [](const auto &b) { return b.getName() == "Use Flute roll"; });
		check(use != nullptr && !use->isEnabled() && use->getButtonText() == "Needs a flute", "a sitar is told what it needs");
	}

	// The air over the fingers: where it ends, and the breaths that are written in it.
	void breathed()
	{
		Studio s;
		VirtualKeyboard hands(*s.processor); // bodies are solved once there is sound
		set(s.processor->getAPVTS(), "m1_breathing", 1.0f);
		hands.settle();
		enterRoll(*s.editor, 0);
		Phrase phrase = s.phrase();
		phrase.enabled = phrase.flute = true;
		phrase.length = phrase.loopEnd = 32.0;
		phrase.notes.clear();
		for (int i = 0; i < 8; ++i)
			phrase.notes.push_back({4.0 * i, i % 2 == 0 ? 3.98 : 3.9, NOTE + (i * 5) % 12, 0.95f});
		phrase.curve(BREATH_LANE) = {{0.0, 0.5f}, {8.0, 0.62f}, {20.0, 0.7f}, {30.0, 0.4f}};
		s.write(phrase);
		s.editor->setSize(1500, 940);
		frames(*s.editor, 20);
		check(s.air() != nullptr && s.air()->getHeight() < 30, "with little room it is a line, and the notes keep theirs");
		press(*s.editor, "Whole height");
		press(*s.editor, "Whole phrase");
		frames(*s.editor, 20);
		s.until([&] { return s.air() != nullptr && !s.air()->line().first.empty(); });
		auto *air = s.air();
		if (air == nullptr)
			return check(false, "no air over the notes");
		std::printf("    %d breaths caught, %d the second time round\n", static_cast<int>(air->line().gasps.size()), static_cast<int>(air->line().gaspsAgain.size()));
		check(air->line().runsOut() && air->getHeight() > 40, "over a flute roll, the air is open and shows where it ends");
		preview(*s.editor, "flute-air-red.png");

		const auto place = [&](double time) { return juce::Point<float>(air->x(time), static_cast<float>(air->getHeight()) * 0.7f); };
		dragMouse(*air, place(4.0), place(4.0));
		frames(*s.editor);
		check(s.phrase().breaths.size() == 1 && std::abs(s.phrase().breaths[0].start - 4.0) < 1e-6 && s.phrase().notes == phrase.notes, "a click writes a breath, and no note moves");
		auto one = s.phrase().breaths.empty() ? BreathMark{} : s.phrase().breaths[0];
		dragMouse(*air, place(one.start + 0.5 * one.length), place(one.start + 0.5 * one.length + 3.0));
		frames(*s.editor);
		check(s.phrase().breaths.size() == 1 && std::abs(s.phrase().breaths[0].start - 7.0) < 0.26 && std::abs(s.phrase().breaths[0].length - one.length) < 1e-6, "it is moved by its middle");
		one = s.phrase().breaths[0];
		dragMouse(*air, place(one.end()), place(one.end() + 0.5));
		frames(*s.editor);
		check(s.phrase().breaths.size() == 1 && std::abs(s.phrase().breaths[0].length - one.length - 0.5) < 0.1 && std::abs(s.phrase().breaths[0].start - one.start) < 1e-6, "and made longer by its edge");
		s.processor->edits().move(false);
		frames(*s.editor);
		check(s.phrase().breaths == BreathMarks::List{one}, "undone in one step");

		check(press(*s.editor, "Find the breaths"), "a button finds the others");
		frames(*s.editor, 6);
		const auto found = s.phrase().breaths;
		std::printf("    %d breaths once they are found\n", static_cast<int>(found.size()));
		check(found.size() > 1 && !air->line().runsOut() && std::find(found.begin(), found.end(), one) != found.end(), "nobody is out of breath any more, and the breath of the artist stays");
		frames(*s.editor, 20);
		preview(*s.editor, "flute-air.png");
		s.processor->edits().move(false);
		frames(*s.editor);
		check(s.phrase().breaths.size() == 1, "all undone in one step");
		s.processor->edits().move(true);
		frames(*s.editor);
		check(s.phrase().breaths == found, "and done again");

		s.lockBreaths();
		dragMouse(*air, place(30.0), place(30.0));
		frames(*s.editor);
		check(s.phrase().breaths == found, "locked, nothing is written");
		s.lockBreaths();

		press(*s.editor, "Fold the air");
		frames(*s.editor);
		check(air->isShowing() && air->getHeight() < 30, "folded, it stays as a line");
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		Studio back;
		back.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		enterRoll(*back.editor, 0);
		frames(*back.editor, 10);
		const auto reopened = back.phrase().breaths;
		const bool same = std::equal(reopened.begin(), reopened.end(), found.begin(), found.end(), [](const auto &a, const auto &b) { return std::abs(a.start - b.start) < 1e-6 && std::abs(a.length - b.length) < 1e-6; });
		check(same && back.air() != nullptr && back.air()->getHeight() < 30, "saved and opened again, breaths and line");
		press(*s.editor, "Open the air");

		set(s.processor->getAPVTS(), "m1_breathing", 0.0f);
		s.until([&] { return air->line().endless; });
		check(air->line().endless && !air->line().runsOut(), "an endless breath has no line");
		loadInstrument(*s.processor, "Sitar");
		frames(*s.editor, 10);
		s.until([&] { return !air->isForeseen(); });
		check(s.phrase().breaths == found && air->isShowing() && !air->isForeseen(), "over a string they wait, in sight");
		for (const auto &[w, h] : {std::pair{1000, 640}, {2000, 1100}})
		{
			s.editor->setSize(w, h);
			frames(*s.editor);
			check(air->isShowing() && air->getWidth() > 300, "it fits in a window of any size");
		}
	}

	// The notes where the fingers are, or where they sound, and the brushes of the breath over them.
	void fingered()
	{
		ui::PhraseFrame folding;
		folding.foldFrom = 59;
		folding.foldSpan = 12;
		bool rows = folding.shown(59) == 59 && folding.shown(71) == 59 && folding.shown(82) == 70 && folding.shown(58) == 70 && folding.shown(0) == 60;
		folding.foldSpan = 0;
		rows &= folding.shown(82) == 82;
		check(rows, "every key has its fingering");
		Studio s;
		VirtualKeyboard hands(*s.processor);
		hands.settle();
		enterRoll(*s.editor, 0);
		press(*s.editor, "Whole height");
		Phrase phrase = s.phrase();
		phrase.enabled = phrase.flute = true;
		phrase.length = phrase.loopEnd = 16.0;
		phrase.notes = {{0.0, 2.0, NOTE, 0.6f}, {2.0, 2.0, NOTE + 12, 0.6f}, {4.0, 2.0, NOTE + 7, 0.6f}, {6.0, 4.0, NOTE + 19, 0.6f}, {12.0, 3.0, NOTE + 2, 0.6f}};
		s.write(phrase);
		press(*s.editor, "Whole phrase");
		auto *roll = findVisible<PhraseRoll>(*s.editor, [](const PhraseRoll &r) { return r.isShowing(); });
		if (roll == nullptr)
			return check(false, "no notes");
		s.until([&] { return roll->getFrame().folds(); });
		const auto middle = [&](int note) { return roll->boundsOf(s.phrase().notes[static_cast<std::size_t>(note)]).getCentre(); };
		check(roll->getFrame().folds() && std::abs(middle(0).y - middle(1).y) < 0.5f && std::abs(middle(2).y - middle(3).y) < 0.5f && s.phrase().notes == phrase.notes, "an octave higher, the fingers are the same");
		const auto press2 = [&](const char *name)
		{
			auto *button = named<juce::Button>(*s.editor, name);
			if (button == nullptr)
				return check(false, name);
			const auto centre = button->getLocalBounds().getCentre().toFloat();
			dragMouse(*button, centre, centre);
			frames(*s.editor);
		};
		// Moved by a fingering, a note stays in its octave.
		const float row = roll->getFrame().rowHeight();
		dragMouse(*roll, middle(1), middle(1).translated(0.0f, -2.0f * row));
		frames(*s.editor);
		check(s.phrase().notes[1].note == NOTE + 14 && s.phrase().notes[0].note == NOTE, "two fingerings up, two semitones, in its own octave");
		s.processor->edits().move(false);
		frames(*s.editor);

		press2("Climb");
		const auto at = [&](double time, int note) { return juce::Point<float>(roll->getFrame().x(time), middle(note).y); };
		dragMouse(*roll, at(13.0, 4), at(14.0, 4));
		frames(*s.editor);
		auto now = s.phrase();
		auto climbed = BreathBrush::climbed(now, now.notes[4], false);
		check(now.notes == phrase.notes && climbed.size() == 1 && std::abs(climbed[0].start - 13.0) < 0.1 && std::abs(climbed[0].end() - 14.0) < 0.1, "Climb writes the breath under the hand, and no note moves");
		dragMouse(*roll, at(1.0, 0), at(1.0, 0));
		frames(*s.editor);
		now = s.phrase();
		check(BreathBrush::climbed(now, now.notes[0], false).size() == 1, "a click climbs the whole note");
		press2("Vibrato");
		dragMouse(*roll, at(6.5, 3), at(9.5, 3).translated(0.0f, -20.0f));
		frames(*s.editor, 20);
		now = s.phrase();
		check(now.curve(BREATH_LANE).size() > 40 && now.notes == phrase.notes && s.board(BREATH_LANE) != nullptr, "Vibrato is written in the breath, in sight below");
		preview(*s.editor, "flute-fingers.png");
		press2("Climb");
		dragMouse(*roll, at(1.0, 0), at(1.0, 0));
		frames(*s.editor);
		now = s.phrase();
		check(BreathBrush::climbed(now, now.notes[0], false).empty(), "a second click brings it down");
		s.processor->edits().move(false);
		frames(*s.editor);
		check(BreathBrush::climbed(s.phrase(), phrase.notes[0], false).size() == 1, "undone in one step");
		press2("Climb"); // put down
		const auto count = s.phrase().notes.size();
		dragMouse(*roll, at(11.0, 4), at(11.0, 4));
		frames(*s.editor);
		check(s.phrase().notes.size() == count + 1, "the brush put down, a click writes a note again");
		s.processor->edits().move(false);
		frames(*s.editor);

		press2("One octave");
		check(!roll->getFrame().folds() && std::abs(middle(0).y - middle(1).y - 12.0f * roll->getFrame().rowHeight()) < 1.0f, "as heard, it is an octave higher");
		frames(*s.editor, 20);
		preview(*s.editor, "flute-heard.png");
		juce::MemoryBlock saved;
		s.processor->getStateInformation(saved);
		Studio back;
		check(back.processor->viewState().oneOctave.load(), "a new session has one octave");
		back.processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		check(!back.processor->viewState().oneOctave.load(), "the choice is saved");

		// Another instrument: no fingers, nothing lost.
		press(*s.editor, "Roll");
		frames(*s.editor);
		press(*s.editor, "Use Piano roll");
		frames(*s.editor);
		auto *climb = named<juce::Button>(*s.editor, "Climb");
		check(climb == nullptr || !climb->isShowing(), "a piano roll has none of it");
	}

	// No holes: the notes are its harmonics.
	void harmonics()
	{
		Studio s("Fujara");
		VirtualKeyboard hands(*s.processor);
		hands.settle();
		enterRoll(*s.editor, 0);
		press(*s.editor, "Whole height");
		auto *roll = findVisible<PhraseRoll>(*s.editor, [](const PhraseRoll &r) { return r.isShowing(); });
		if (roll == nullptr)
			return check(false, "no notes");
		const auto fingers = Flutes::fingers(s.processor->bodies().modules[0]);
		check(fingers.natural && !roll->getFrame().folds(), "a fujara has no fingerings");
		Phrase phrase = s.phrase();
		phrase.enabled = phrase.flute = true;
		phrase.length = phrase.loopEnd = 8.0;
		phrase.notes = {{0.0, 1.0, fingers.keyOf(2), 0.6f}, {1.0, 1.0, fingers.keyOf(3), 0.6f}, {2.0, 1.0, fingers.keyOf(4), 0.6f}, {3.0, 1.0, fingers.keyOf(5), 0.6f}};
		s.write(phrase);
		press(*s.editor, "Whole phrase");
		frames(*s.editor, 5);
		const auto &frame = roll->getFrame();
		dragMouse(*roll, {frame.x(5.05), frame.row(fingers.keyOf(4) + 1).getCentreY()}, {frame.x(5.05), frame.row(fingers.keyOf(4) + 1).getCentreY()});
		frames(*s.editor);
		const auto written = s.phrase().notes;
		check(written.size() == 5 && written.back().note == fingers.keyOf(4), "a note written beside a harmonic falls on it");
		roll->keyPressed(juce::KeyPress(juce::KeyPress::upKey));
		frames(*s.editor);
		check(s.phrase().notes.back().note == fingers.keyOf(5), "an arrow goes to the next one");
		roll->keyPressed(juce::KeyPress(juce::KeyPress::downKey));
		roll->keyPressed(juce::KeyPress(juce::KeyPress::downKey));
		frames(*s.editor, 20);
		check(s.phrase().notes.back().note == fingers.keyOf(3), "and back");
		preview(*s.editor, "flute-harmonics.png");
	}

	// Played by the sequencer, with real time going by.
	void heard()
	{
		Studio s;
		Phrase phrase = s.phrase();
		phrase.enabled = phrase.flute = true;
		phrase.length = phrase.loopEnd = 8.0;
		phrase.notes = {{0.0, 8.0, NOTE, 0.6f}};
		phrase.curve(BREATH_LANE) = {{0.0, 0.5f}, {3.0, 0.5f}, {3.3, 0.86f}, {6.0, 0.86f}, {6.3, 0.0f}, {8.0, 0.0f}};
		s.write(phrase);
		VirtualKeyboard hands(*s.processor);
		hands.settle();
		hands.listen();
		press(*s.editor, "Play");
		hands.wait(4.0);
		press(*s.editor, "Play");
		const auto over = [&](double at) { return hands.tone(HZ, at) - hands.tone(2.0 * HZ, at); };
		std::printf("    the note over its octave: %.1f dB, then %.1f; %.1f dB, then %.1f without breath\n", over(1.0), over(2.6), hands.level(1.0, 1.4), hands.level(3.7, 3.95));
		check(over(1.0) > 3.0 && over(2.6) < -3.0, "it climbs an octave where it is written");
		check(hands.level(3.7, 3.95) < hands.level(1.0, 1.4) - 20.0, "and is silent without breath");
	}

	// Whoever plays along while recording: the wheel is the breath of a flute, and it is written.
	void recorded()
	{
		Studio s;
		Phrase phrase = s.phrase();
		phrase.enabled = phrase.flute = true;
		phrase.length = phrase.loopEnd = 16.0;
		phrase.notes = {{0.0, 16.0, NOTE, 0.6f}};
		s.write(phrase);
		VirtualKeyboard hands(*s.processor);
		hands.settle();
		set(s.processor->getAPVTS(), "m1_blow_wheel", 1.0f);
		press(*s.editor, "Record");
		press(*s.editor, "Play");
		const auto wait = [&](double seconds)
		{
			for (double left = seconds; left > 1e-6; left -= 0.01)
			{
				hands.wait(0.01);
				s.processor->followTake();
			}
		};
		wait(1.0);
		for (int value = 0; value <= 100; value += 10)
		{
			hands.control(1, value);
			wait(0.1);
		}
		wait(0.5);
		press(*s.editor, "Record");
		press(*s.editor, "Play");
		frames(*s.editor);
		const auto curve = s.phrase().curve(BREATH_LANE);
		float most = 0.0f;
		for (const auto &point : curve)
			most = std::max(most, point.value);
		std::printf("    %d points, up to %.2f\n", static_cast<int>(curve.size()), static_cast<double>(most));
		check(curve.size() > 2 && std::abs(most - 0.5f - 0.5f * 100.0f / 127.0f) < 0.03f && s.phrase().notes.size() == 1, "the wheel turned during a take is written as a breath");
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	written();
	breathed();
	fingered();
	harmonics();
	refused();
	heard();
	recorded();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
