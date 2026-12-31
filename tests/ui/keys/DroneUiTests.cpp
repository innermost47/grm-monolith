// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/EditorHarness.hpp"
#include "core/drones/DroneConstants.hpp"
#include "core/projects/FactoryShelves.hpp"
#include "widgets/keys/KeyboardDock.h"
#include "widgets/rolls/phrase/PhraseRoll.h"

// An instrument that holds drones, as the artist finds it: its page, its keys on the keyboard, and its notes in the rolls.
using namespace grmtest::editor;
using namespace instrument;

namespace
{
	constexpr double RATE = 48000.0;
	constexpr int BLOCK = 480, HOLDER = 1, KEY = 36, MELODY = 69;
	const juce::String PREFIX = "m2_";

	struct Window
	{
		juce::File folder = juce::File::createTempFile("grm-drones");
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
		std::unique_ptr<GrmMonolithPluginEditor> editor;

		explicit Window(const char *preset)
		{
			processor->prepareToPlay(RATE, BLOCK);
			processor->viewState().keyboard.store(true);
			editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
			editor->setSize(Desk::WIDTH, Desk::HEIGHT);
			openAside(*editor);
			loadInstrument(*processor, preset);
			flushChanges();
			frames(*editor);
			settle();
		}
		void settle() // the solver answers on its own thread, in its own time
		{
			constexpr int LATEST = 400;
			const auto turn = processor->solverTurns() + 2; // the one under way may have read before
			for (int i = 0; i < 20 || (static_cast<std::int32_t>(processor->solverTurns() - turn) < 0 && i < LATEST); ++i)
			{
				juce::Thread::sleep(20);
				hear(0.03);
			}
		}
		~Window()
		{
			editor.reset();
			folder.deleteRecursively();
		}
		float read(const juce::String &suffix) { return processor->getAPVTS().getRawParameterValue(PREFIX + suffix)->load(); }
		void hear(double seconds, const juce::MidiMessage *first = nullptr)
		{
			juce::AudioBuffer<float> audio(juce::jmax(2, processor->getTotalNumOutputChannels()), BLOCK);
			for (int i = 0; i < juce::roundToInt(seconds * RATE / BLOCK); ++i)
			{
				juce::MidiBuffer midi;
				if (i == 0 && first != nullptr)
					midi.addEvent(*first, 0);
				audio.clear();
				processor->processBlock(audio, midi);
				if (i % 8 == 0)
					juce::Thread::sleep(2); // the solver answers on its own thread
			}
			frames(*editor);
		}
		unsigned sounding() const { return processor->dronesOf(HOLDER); }
		PianoKeys &keys() { return named<KeyboardDock>(*editor, "Keyboard dock")->getKeys(); }
		juce::Colour keyColour(int note) // in the middle of what is seen of it
		{
			auto &piano = keys();
			const auto at = piano.keyBounds(note);
			return piano.createComponentSnapshot(piano.getLocalBounds()).getPixelAt(juce::roundToInt(at.getCentreX()), juce::roundToInt(at.getBottom() - 30.0f));
		}
	};

	int entersAndLeaves()
	{
		Window w("Duduk");
		const auto on = juce::MidiMessage::noteOn(1, MELODY, 0.7f), off = juce::MidiMessage::noteOff(1, MELODY);
		int bad = !held(w.read(drones::ON_ID) == 1.0f && w.sounding() == 0, __LINE__);
		w.hear(0.5, &on);
		bad += !held(w.sounding() == 1u, __LINE__); // the second duduk enters under the first
		preview(*w.editor, "build/claude/cap/drone-overview.png");
		w.hear(1.0, &off);
		bad += !held(w.sounding() == 1u, __LINE__);
		w.hear(4.0);
		return bad + !held(w.sounding() == 0, __LINE__);
	}

	int theirKeys()
	{
		Window w("Highland Bagpipe");
		const auto still = w.keyColour(KEY);
		const auto at = w.keys().keyBounds(KEY);
		int bad = !held(clickWindow(w.keys(), {at.getCentreX(), at.getBottom() - 12.0f}, 1, juce::ModifierKeys::leftButtonModifier, [&] { w.hear(0.1); }), __LINE__);
		w.hear(0.3);
		bad += !held(w.sounding() == 1u && w.keyColour(KEY) != still, __LINE__); // the finger is up, the drone goes on, its key says so
		preview(*w.editor, "build/claude/cap/drone-keys.png");
		clickWindow(w.keys(), {at.getCentreX(), at.getBottom() - 12.0f}, 1, juce::ModifierKeys::leftButtonModifier, [&] { w.hear(0.1); });
		w.hear(0.3);
		return bad + !held(w.sounding() == 0 && w.keyColour(KEY) == still, __LINE__);
	}

	int theirPage()
	{
		Window w("Uilleann Pipes");
		showView(*w.processor, *w.editor, MainView::Focus, HOLDER);
		if (!turnTo(*w.editor, "Drones"))
			return missing(__LINE__);
		preview(*w.editor, "build/claude/cap/drone-page.png");
		auto *on = reach<ParamSwitch>(*w.editor, PREFIX + drones::ON_ID);
		auto *note = reach<ParamMenu>(*w.editor, PREFIX + drones::noteId(3));
		auto *key = reach<ParamMenu>(*w.editor, PREFIX + drones::keyId(3));
		auto *after = reach<ParamKnob>(*w.editor, PREFIX + drones::AFTER_ID);
		if (on == nullptr || note == nullptr || key == nullptr || after == nullptr)
			return missing(__LINE__);
		int bad = !held(on->isEnabled() && after->isEnabled() && !key->isEnabled(), __LINE__); // no note, no key to give it
		note->choose(26 + 1);
		key->choose(41 + 1);
		flushChanges();
		bad += !held(key->isEnabled() && w.read(drones::noteId(3)) == 27.0f, __LINE__);
		w.settle();
		const auto press = juce::MidiMessage::noteOn(1, 41, 0.7f), lift = juce::MidiMessage::noteOff(1, 41);
		w.hear(0.1, &press);
		w.hear(0.2, &lift);
		bad += !held(w.sounding() == 8u, __LINE__); // a fourth drone, made here
		w.processor->edits().move(false);
		w.processor->edits().move(false);
		flushChanges();
		w.settle();
		return bad + !held(w.read(drones::noteId(3)) == 0.0f && w.sounding() == 0, __LINE__); // undone, it leaves
	}

	int theirRows()
	{
		Window w("Highland Bagpipe");
		w.processor->viewState().sequencer.store(true);
		showView(*w.processor, *w.editor, MainView::Focus, 0);
		if (!enterRoll(*w.editor, 0))
			return missing(__LINE__);
		w.hear(0.2);
		auto *roll = named<PhraseRoll>(*w.editor, "Phrase notes");
		if (roll == nullptr)
			return missing(__LINE__);
		roll->shiftPitch(6.0);
		frames(*w.editor);
		preview(*w.editor, "build/claude/cap/drone-roll.png");
		const auto row = [&](int note)
		{
			const auto area = roll->getFrame().row(note);
			return roll->createComponentSnapshot(roll->getLocalBounds()).getPixelAt(juce::roundToInt(area.getCentreX()) + 3, juce::roundToInt(area.getY() + 0.25f * area.getHeight()));
		};
		const auto cold = [&](int note) { return static_cast<int>(row(note).getBlue()) - static_cast<int>(row(note).getRed()); }; // the blue of the second module
		return !held(cold(57) > cold(59) + 10, __LINE__);
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI gui;
	int failures = 0;
	const std::pair<const char *, int (*)()> scenes[] = {{"the drone of a duduk enters with it, and leaves after", entersAndLeaves}, {"a key of the keyboard starts a drone and stops it", theirKeys}, {"the artist makes one more", theirPage}, {"the rolls show the notes they hold", theirRows}};
	for (const auto &[name, scene] : scenes)
	{
		const int failed = scene();
		std::printf("  [%s] %s\n", failed == 0 ? "ok" : "FAIL", name);
		failures += failed;
	}
	return failures == 0 ? 0 : 1;
}
