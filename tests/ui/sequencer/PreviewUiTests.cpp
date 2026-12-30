// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/strings/StringSetConstants.hpp"
#include "core/projects/ViewMemory.h"
#include "models/bodies/ExciterType.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/rolls/NoteGridPicker.h"
#include "widgets/pads/PadGrid.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/RollChoice.h"
#include "widgets/rolls/StringsRoll.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/sequencer/tracks/TrackLine.h"
#include <cmath>
#include <cstdio>
#include <set>

// What a hand writes is heard as it writes it, in the steps and in every roll, and one button makes all of it silent.
namespace
{
	using namespace grmtest::editor;
	constexpr double RATE = 48000.0;
	constexpr int BLOCK = 480;

	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("preview-test"));
		std::unique_ptr<GrmMonolithPluginEditor> editor;
		juce::AudioBuffer<float> sound;
		bool ok = true;

		Bench()
		{
			processor->prepareToPlay(RATE, BLOCK);
			sound.setSize(processor->getTotalNumOutputChannels(), BLOCK);
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			openAside(*editor);
			knob("m1_geom", instrument::GEOM_STRING);
			knob("m1_exciter", instrument::ExciterPluck);
			knob("m1_loss", 1.0f); // it dies at once
			knob("m1_release", 1.0f);
			for (const char *other : {"m2_geom", "m3_geom", "m4_geom"})
				knob(other, 0.0f);
		}

		void knob(const juce::String &id, float value) { set(processor->getAPVTS(), id, value); }

		// The keys of the first module that sound within a moment, then silence again.
		std::set<int> heard()
		{
			std::set<int> notes;
			for (int i = 0; i < 300; ++i)
			{
				frames(*editor, 1);
				juce::MidiBuffer none;
				sound.clear();
				processor->processBlock(sound, none);
				bool rings = false;
				for (int voice = 0; voice < instrument::VOICE_POOL_SIZE; ++voice)
					if (const int note = juce::roundToInt(processor->roomNote(0, voice)); note >= 0)
					{
						notes.insert(note);
						rings = true;
					}
				if (!rings && i > 6)
					break;
			}
			return notes;
		}

		void check(bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		}
	};

	std::string names(const std::set<int> &notes)
	{
		std::string all;
		for (const int note : notes)
			all += std::to_string(note) + " ";
		return all;
	}
}

int main()
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Bench b;
	frames(*b.editor, 5);
	b.heard();
	auto &data = b.processor->getSequencerData();
	auto &view = b.processor->viewState();
	const auto both = [&](const char *what, int expected, const auto &gesture)
	{
		view.notesHeard.store(true);
		gesture();
		const auto on = b.heard();
		view.notesHeard.store(false);
		gesture();
		const auto off = b.heard();
		view.notesHeard.store(true);
		std::printf("    heard: %s\n", names(on).c_str());
		b.check(!on.empty() && (expected < 0 || on.count(expected) == 1) && off.empty(), what);
	};

	auto *button = named<IconButton>(*b.editor, "Hear notes");
	b.check(button != nullptr && button->getToggleState(), "the sequencer has its loudspeaker, which is on");
	if (button == nullptr)
		return 1;
	button->setToggleState(false, juce::sendNotificationSync);
	button->onClick();
	instrument::ViewState again;
	instrument::ViewMemory::fromXml(*instrument::ViewMemory::toXml(view), again);
	b.check(!view.notesHeard.load() && !again.notesHeard.load(), "a click makes it silent, and the session keeps it");
	button->setToggleState(true, juce::sendNotificationSync);
	button->onClick();

	// The steps.
	auto *lane = named<TrackLane>(*b.editor, "m1_track");
	if (lane == nullptr)
		return 1;
	data.steps(0)[2].note.store(64);
	both("a step that is written is heard", 64, [&]
	{
		data.steps(0)[2].gate.store(false);
		const auto at = lane->strokeAt(2);
		dragMouse(*lane, at, at);
	});
	view.openTracks.store(instrument::OpenTracks::BY_HAND);
	frames(*b.editor);
	both("so is one that is written on a folded track", 64, [&]
	{
		data.steps(0)[2].gate.store(false);
		auto &glance = named<TrackLine>(*b.editor, "m1_line")->getGlance();
		const auto at = glance.cell(2).getCentre();
		dragMouse(glance, at, at);
	});
	view.openTracks.store(instrument::OpenTracks::AS_CHOSEN);
	frames(*b.editor);
	both("the note that is picked for a step is heard", -1, [&]
	{
		const auto at = lane->noteBounds(2).getCentre();
		dragMouse(*lane, at, at);
		flushChanges();
		if (auto *grid = findVisible<NoteGridPicker>(*b.editor, [](const auto &) { return true; }))
			dragMouse(*grid, grid->getLocalBounds().toFloat().getCentre(), grid->getLocalBounds().toFloat().getCentre());
		flushChanges();
	});

	// The roll, large and small.
	data.steps(0)[2].gate.store(false);
	showView(*b.processor, *b.editor, instrument::MainView::Overview);
	enterRoll(*b.editor, 0);
	auto *writer = findVisible<PhraseEditor>(*b.editor, [](const auto &) { return true; });
	auto *roll = named<PhraseRoll>(*b.editor, "Phrase notes");
	if (writer == nullptr || roll == nullptr)
		return missing(__LINE__);
	const auto phrase = [&] { return data.phrases.edit({data.editedScene.load(), 0}); };
	const auto clear = [&](std::initializer_list<instrument::PhraseNote> notes)
	{
		auto p = phrase();
		p.notes = notes;
		p.enabled = true;
		data.phrases.set({data.editedScene.load(), 0}, std::move(p));
		frames(*b.editor);
	};
	instrument::PhraseNote sixty;
	sixty.start = 1.0;
	sixty.length = 0.5;
	sixty.note = 60;
	const auto key = [&](int note, double at) { return juce::Point<float>(roll->getFrame().x(at), roll->getFrame().row(note).getCentreY()); };
	clear({sixty});
	both("a note that is written in the roll is heard", 62, [&]
	{
		clear({sixty});
		dragMouse(*roll, key(62, 0.1), key(62, 0.1));
	});
	both("a note that is taken is heard, and every row it goes through", 63, [&]
	{
		clear({sixty});
		dragMouse(*roll, key(60, 1.25), key(63, 1.25));
	});
	both("the arrows move it aloud", 61, [&]
	{
		clear({sixty});
		const bool wanted = view.notesHeard.load();
		view.notesHeard.store(false); // taken in silence
		dragMouse(*roll, key(60, 1.25), key(60, 1.25));
		view.notesHeard.store(wanted);
		roll->keyPressed(juce::KeyPress(juce::KeyPress::upKey));
	});
	{
		auto p = phrase();
		p.drone = true;
		p.notes.clear();
		data.phrases.set({data.editedScene.load(), 0}, std::move(p));
		frames(*b.editor);
	}
	both("the line of a drone is heard under the hand", 62, [&] { dragMouse(*roll, key(60, 0.2), key(62, 2.0)); });
	{
		auto p = phrase();
		p.drone = false;
		data.phrases.set({data.editedScene.load(), 0}, std::move(p));
	}
	clear({sixty});
	writer->close();
	frames(*b.editor, 5);
	auto *small = named<PhraseRoll>(*b.editor, "Phrase notes");
	b.check(small != nullptr && small != roll, "the lane shows its phrase");
	if (small != nullptr)
		both("and what is taken there is heard too", 60, [&]
		{
			const auto at = small->boundsOf(sixty).getCentre();
			dragMouse(*small, at, at);
		});

	// The cycle of a tanpura.
	b.knob("m1_string_set", static_cast<float>(instrument::Tanpura));
	b.knob("m1_tanpura_auto", 1.0f);
	frames(*b.editor, 5);
	b.heard();
	lane->onPhrase(instrument::NOTE_LANE);
	frames(*b.editor, 5);
	if (auto *cycle = findVisible<StringsRoll>(*b.editor, [](const auto &) { return true; }))
		both("a string of the tanpura that is touched is heard", instrument::courses::TANPURA_KEYS[instrument::courses::TANPURA_ORDER[0]], [&] { dragMouse(*cycle, cycle->dropAt(0), cycle->dropAt(0)); });
	else
		b.check(false, "a tanpura has its cycle");

	// Written while the host makes no sound: nothing waits for it to start again.
	b.heard();
	for (int note = 50; note < 90; ++note)
	{
		b.processor->screenKeys().play(note, 1.0f, 0);
		b.processor->screenKeys().play(note, 0.0f, 0);
	}
	juce::Thread::sleep(600);
	b.check(b.heard().empty(), "what was clicked while no sound was made is forgotten");

	std::printf("%s\n", b.ok ? "PASSED" : "FAILED");
	return b.ok ? 0 : 1;
}
