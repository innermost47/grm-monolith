// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// A flute is written as it is played: the fingers, and under them the breath and the lips.
#include "support/stage/EditorHarness.hpp"
#include "support/stage/VirtualKeyboard.hpp"
#include "core/projects/PresetManager.h"
#include "core/rolls/SoundRolls.h"
#include "core/winds/BreathKnobs.hpp"
#include "widgets/gestures/CurveRack.h"
#include "widgets/rolls/RollCard.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/rolls/phrase/PhraseCurve.h"
#include "widgets/rolls/phrase/PhraseEditor.h"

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
	refused();
	heard();
	recorded();
	std::printf("%d failures\n", failures);
	return failures != 0;
}
