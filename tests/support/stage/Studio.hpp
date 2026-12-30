// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/recording/TakeLibrary.h"
#include "support/stage/Application.hpp"
#include "support/reference/TestPart.h"
#include "support/stage/EditorHarness.hpp"
#include "widgets/mix/MixerStrip.h"
#include "widgets/mix/StripDetail.h"
#include "widgets/projects/FileQuestion.h"
#include "widgets/recording/MasterPanel.h"
#include "widgets/recording/TakeRow.h"

// The application with its mixer open, as it is found by who wants to record.
namespace grmtest::studio
{
	using namespace grmtest::editor;
	using namespace instrument;
	inline int failures = 0;
	inline constexpr double RATE = 48000.0;
	inline constexpr int BLOCK = 480;

	inline void check(bool condition, const char *what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what);
		failures += !condition;
	}

	inline juce::String shots; // the folder of the pictures, when the test is given one
	inline void shot(juce::Component &window, const juce::String &name)
	{
		if (shots.isNotEmpty())
			preview(window, shots + "/" + name + ".png");
	}

	struct Studio
	{
		explicit Studio(const juce::File &root, int height = 0, const juce::PropertySet &kept = {}) : settings(kept), folder(root.getChildFile("Takes")), app(root.getChildFile("Presets"), settings)
		{
			folder.createDirectory();
			recorder().choose(folder);
			app.processor->preferences().setVisited();
			app.processor->setRateAndBufferSizeDetails(RATE, BLOCK);
			app.processor->prepareToPlay(RATE, BLOCK);
			auto &view = app.processor->viewState();
			view.sequencer.store(false);
			view.mixer.store(true);
			view.mixerHeight.store(height);
			window = std::make_unique<GrmMonolithPluginEditor>(*app.processor);
			openAside(*window);
			window->setSize(1500, 940);
			frames(*window);
			window->closeHome();
			showView(*app.processor, *window, MainView::Overview);
		}
		MasterRecorder &recorder() { return app.processor->standalone()->recorder; }
		TakePlayer &player() { return app.processor->standalone()->takes; }

		// Sound goes by, and the window with it. A key is held, unless `silent`.
		void run(double seconds, bool silent = false)
		{
			juce::AudioBuffer<float> buffer(app.processor->getTotalNumOutputChannels(), BLOCK);
			for (int b = 0; b < juce::roundToInt(seconds * RATE / BLOCK); ++b)
			{
				juce::MidiBuffer midi;
				if (!silent && b % 50 == 0)
					midi.addEvent(juce::MidiMessage::noteOn(1, 62, 0.8f), 0);
				buffer.clear();
				app.processor->processBlock(buffer, midi);
				recorded += recorder().isRecording() ? BLOCK : 0;
				sounded = juce::jmax(sounded, buffer.getMagnitude(0, BLOCK));
				if (b % 10 == 0)
					frames(*window, 1);
				if (b % 25 == 0)
					juce::Thread::sleep(10);
			}
			frames(*window, 2);
		}
		template <typename Condition>
		bool waits(Condition condition)
		{
			for (int i = 0; i < 500 && !condition(); ++i)
			{
				run(0.01, true);
				juce::Thread::sleep(8);
			}
			return condition();
		}
		juce::Component *strip(const juce::String &name) { return named<MixerStrip>(*window, name); }
		// On the name of the strip, where no knob is.
		void choose(const juce::String &name)
		{
			auto *one = strip(name);
			clickWindow(*one, {0.5f * static_cast<float>(one->getWidth()), 8.0f}, 1);
			frames(*window);
		}
		MasterPanel *panel() { return named<MasterPanel>(*window, "Master panel"); }
		TakeRow *row(int index)
		{
			auto *list = panel() ? findVisible<juce::ListBox>(*panel(), [](const auto &) { return true; }) : nullptr;
			return list != nullptr ? dynamic_cast<TakeRow *>(list->getComponentForRowNumber(index)) : nullptr;
		}
		int rows()
		{
			auto *list = panel() ? named<TakeList>(*panel(), "Takes") : nullptr;
			return list != nullptr ? list->count() : 0;
		}
		bool turn()
		{
			auto *found = named<RecordButton>(*window, "Record the master");
			if (found == nullptr || !found->isEnabled())
				return false;
			clickWindow(*found, found->getLocalBounds().getCentre().toFloat(), 1);
			frames(*window);
			return true;
		}
		RecordMark *mark(juce::Component &in) { return named<RecordMark>(in, "Recording mark"); }
		juce::String said()
		{
			juce::String all;
			for (auto *child : panel()->getChildren())
				if (auto *label = dynamic_cast<juce::Label *>(child))
					all << label->getText();
			return all;
		}
		// A take of that length, by hand.
		void take(double seconds)
		{
			turn();
			run(seconds);
			turn();
		}

		juce::PropertySet settings;
		juce::File folder;
		Application app;
		std::unique_ptr<GrmMonolithPluginEditor> window;
		float sounded = 0.0f;
		juce::int64 recorded = 0; // frames that went by while a take was on
	};

	// [--part 1/5] [the folder of the pictures]
	inline int play(int argc, char *argv[], std::initializer_list<void (*)(const juce::File &)> scenes)
	{
		TestPart part;
		const bool shared = argc > 2 && juce::String(argv[1]) == "--part";
		if (shared && !part.read(argv[2]))
			return 2;
		if (const int at = shared ? 3 : 1; argc > at)
			shots = argv[at];
		const juce::ScopedJuceInitialiser_GUI gui;
		const auto root = juce::File::createTempFile("grm-studio");
		root.createDirectory();
		int scene = 0;
		for (const auto &one : scenes)
		{
			if (part.holds(scene))
				one(root.getChildFile(juce::String(scene)));
			++scene;
		}
		root.deleteRecursively();
		std::printf("%d failure(s)\n", failures);
		return failures;
	}
}
