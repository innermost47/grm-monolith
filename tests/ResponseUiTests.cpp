// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "models/ModuleGeom.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/PhraseCanvas.h"
#include "widgets/Sequencer.hpp"
#include <atomic>
#include <cstdio>
#include <thread>
#if JUCE_WINDOWS
#include <windows.h>
#endif

// The window answers the mouse however long its frames take. Windows delivers a click only once no posted message is
// waiting: a screen refresh posted again as soon as the last one ends would starve the clicks, and the window, still
// animated, would seem frozen. A window timer has the same low priority, so counting its messages counts the clicks
// that would be heard.
#if JUCE_WINDOWS
namespace
{
	constexpr UINT TIMER_MS = 20;
	constexpr double LISTEN_MS = 500.0, SETTLE_MS = 300.0, SLOW_FRAME_MS = 12.0;
	constexpr int HEARD_AT_LEAST = 6; // of the 25 at most
	std::atomic<int> heard{0};

	void CALLBACK tick(HWND, UINT, UINT_PTR, DWORD) { ++heard; }

	void run(double milliseconds)
	{
		const double from = juce::Time::getMillisecondCounterHiRes();
		while (juce::Time::getMillisecondCounterHiRes() - from < milliseconds)
			juce::detail::dispatchNextMessageOnSystemQueue(true);
	}

	int listen()
	{
		run(SETTLE_MS);
		heard = 0;
		run(LISTEN_MS);
		return heard;
	}

	// Longer to draw than a refresh of any screen from 85 Hz up, and drawn at every one.
	struct SlowDrawing : juce::Component
	{
		juce::VBlankAttachment refresh{this, [this](double) { repaint(); }};
		void paint(juce::Graphics &) override
		{
			const double from = juce::Time::getMillisecondCounterHiRes();
			while (juce::Time::getMillisecondCounterHiRes() - from < SLOW_FRAME_MS)
			{
			}
		}
	};
}

int main()
{
	using namespace grmtest::editor;
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("response-test"));
	GrmMonolithPluginEditor editor(*processor);
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto answers = [&](const char *when)
	{
		const int count = listen();
		std::printf("  %d low priority messages in %.0f ms\n", count, LISTEN_MS);
		check(count >= HEARD_AT_LEAST, when);
	};
	for (int i = 0; i < processor->getNumPrograms(); ++i)
		if (processor->getProgramName(i) == "Factory / Darbouka")
			processor->setCurrentProgram(i);
	flushChanges();
	auto &data = processor->getSequencerData();
	auto *sequencer = findVisible<StepSequencerComponent>(editor, [](const auto &) { return true; });
	if (!sequencer)
		return 1;

	const auto timer = SetTimer(nullptr, 0, TIMER_MS, tick);
	editor.setOpaque(true); // a see-through window would be drawn another way than the application's
	editor.addToDesktop(0);
	editor.setVisible(true);
	std::atomic<bool> sounding{true};
	std::thread audio([&]
	{
		constexpr int BLOCK = 480;
		constexpr double RATE = 48000.0;
		processor->prepareToPlay(RATE, BLOCK);
		juce::AudioBuffer<float> block(processor->getTotalNumOutputChannels(), BLOCK);
		while (sounding)
		{
			juce::MidiBuffer none;
			processor->processBlock(block, none);
			juce::Thread::sleep(8);
		}
	});

	auto &step = data.steps(data.editedPattern.load(), 0)[0];
	step.gate.store(true);
	step.hold.store(true);
	data.isPlaying.store(true);
	answers("the steps play");
	for (int turn = 0; turn < 3; ++turn)
	{
		dragMouse(*sequencer, {98.0f, 70.0f}, {98.0f, 70.0f});
		run(SETTLE_MS);
		check(named<PhraseCanvas>(editor, "Phrase canvas") != nullptr, "the curve button opens the held note's phrase");
		answers("the phrase editor is open");
		if (auto *close = button(editor, "Close"))
			close->onClick();
		answers("the phrase editor is closed and its phrase plays");
	}

	if (auto *settings = named<IconButton>(editor, "m1_settings"))
		settings->onClick();
	answers("the drum dialog is open over the playing sequencer");
	auto *drums = named<juce::ComboBox>(editor, "Drum");
	check(drums != nullptr, "the dialog lists the drums");
	if (drums)
		drums->setSelectedId(instrument::DrumDjembe + 1, juce::sendNotificationSync);
	answers("a darbouka became a djembe");
	if (auto *done = button(editor, "Done"))
		done->onClick();

	SlowDrawing slow;
	editor.addAndMakeVisible(slow);
	slow.setBounds(0, 0, 40, 40);
	answers("each frame takes longer than a refresh");

	sounding = false;
	audio.join();
	KillTimer(nullptr, timer);
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
#else
int main() { return 0; } // the other systems do not rank their messages
#endif
