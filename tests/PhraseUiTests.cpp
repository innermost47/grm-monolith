// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/PhraseEdit.h"
#include "support/EditorHarness.hpp"
#include "widgets/PhraseEditor.h"
#include <cmath>
#include <cstdio>

// The phrase editor through real mouse gestures: drawing, moving, selecting, copying, looping, undoing, closing.
namespace
{
	using namespace grmtest::editor;
	using instrument::Phrase;
	bool passed = true;

	void check(bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	}

	juce::MouseEvent mouse(juce::Component &c, juce::Point<float> at, juce::Point<float> down, juce::ModifierKeys mods, int clicks, bool dragged)
	{
		const auto now = juce::Time::getCurrentTime();
		return {juce::Desktop::getInstance().getMainMouseSource(), at, mods, juce::MouseInputSource::defaultPressure, 0.0f, 0.0f, 0.0f, 0.0f,
				&c, &c, now, down, now, clicks, dragged};
	}

	void dragMouse(juce::Component &c, juce::Point<float> from, juce::Point<float> to, int extra = 0, int clicks = 1)
	{
		const juce::ModifierKeys mods(juce::ModifierKeys::leftButtonModifier | extra);
		c.mouseDown(mouse(c, from, from, mods, clicks, false));
		if (from != to)
			for (int k = 1; k <= 8; ++k)
				c.mouseDrag(mouse(c, from + (to - from) * (k / 8.0f), from, mods, clicks, true));
		c.mouseUp(mouse(c, to, from, mods, clicks, from != to));
	}

	bool near(double a, double b) { return std::abs(a - b) < 1e-6; }
}

int main()
{
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("phrase-test"));
	GrmMonolithPluginEditor editor(*processor);
	for (int i = 0; i < processor->getNumPrograms(); ++i)
		if (processor->getProgramName(i) == "Factory / Didgeridoo")
			processor->setCurrentProgram(i);
	flushChanges();

	auto &data = processor->getSequencerData();
	auto *sequencer = findVisible<StepSequencerComponent>(editor, [](const auto &) { return true; });
	if (!sequencer)
		return 1;
	// The phrase button of the first track, at the right of its exciter.
	dragMouse(*sequencer, {98.0f, 70.0f}, {98.0f, 70.0f});
	auto *board = named<PhraseCanvas>(editor, "Phrase canvas");
	auto *lanes = named<juce::ComboBox>(editor, "Phrase lane");
	auto *length = named<juce::Label>(editor, "Phrase length");
	check(board && lanes && length && data.phrases.enabled(0, 0), "the track's button opens its phrase");
	if (!board || !lanes || !length)
		return 1;
	const auto now = [&] { return data.phrases.edit(0, 0); };
	check(now().notes.size() == 1 && near(now().notes[0].length, 16.0), "without steps the phrase starts with one held note");
	std::printf("  lanes: ");
	for (int i = 0; i < lanes->getNumItems(); ++i)
		std::printf("%s%s", lanes->getItemText(i).toRawUTF8(), i + 1 < lanes->getNumItems() ? ", " : "\n");
	bool hasVowel = false, hasMouth = false;
	for (int i = 0; i < lanes->getNumItems(); ++i)
	{
		hasVowel |= lanes->getItemText(i).startsWith("Vowel");
		hasMouth |= lanes->getItemText(i).startsWith("Mouth");
	}
	check(hasVowel && hasMouth, "the didgeridoo's gestures are offered");

	const float width = static_cast<float>(board->getWidth()), top = 30.0f, bottom = static_cast<float>(board->getHeight()) - 6.0f;
	const auto x = [&](double quarter) { return width * static_cast<float>(quarter / 16.0); };
	lanes->setSelectedId(instrument::LfoVowel + 1, juce::sendNotificationSync);
	const auto vowel = [&] { return now().curve(instrument::LfoVowel); };
	const float centre = 0.5f * (top + bottom);
	dragMouse(*board, {x(4.03), centre}, {x(4.03), centre}, 0, 2);
	dragMouse(*board, {x(8.0), bottom}, {x(8.0), bottom}, 0, 2);
	check(vowel().size() == 2 && near(vowel()[0].time, 4.0) && near(vowel()[1].time, 8.0), "a double click adds a point on the grid");
	dragMouse(*board, {x(8.0), bottom}, {x(10.0), top - 20.0f});
	check(vowel().size() == 2 && near(vowel()[1].time, 10.0) && vowel()[1].value > 0.99f, "a point is dragged, within the board");
	processor->edits().move(false);
	check(near(vowel()[1].time, 8.0), "undo takes the whole gesture back");
	processor->edits().move(true);
	check(near(vowel()[1].time, 10.0), "redo gives it again");

	dragMouse(*board, {x(3.0), top + 2.0f}, {x(11.0), top + 2.0f});
	check(near(board->view().selectionStart, 3.0) && near(board->view().selectionEnd, 11.0), "dragging the board selects a stretch");
	board->keyPressed(juce::KeyPress('D', juce::ModifierKeys::commandModifier, 0));
	check(near(now().length, 19.0) && vowel().size() >= 4, "duplicating past the end makes the phrase longer");
	processor->edits().move(false);
	check(near(now().length, 16.0) && vowel().size() == 2, "and is undone at once");
	board->setView(0.0, 16.0);

	board->pencil = true;
	dragMouse(*board, {x(12.0), bottom}, {x(14.0), top});
	board->pencil = false;
	check(vowel().size() >= 4 && near(vowel()[1].time, 10.0), "a drawn curve leaves the rest alone");

	const float strip = 4.0f;
	dragMouse(*board, {x(16.0) - 2.0f, strip}, {x(12.0), strip});
	dragMouse(*board, {x(0.0) + 2.0f, strip}, {x(4.0), strip});
	check(near(now().loopStart, 4.0) && near(now().loopEnd, 12.0), "the loop's handles");
	length->setText("40", juce::sendNotificationSync);
	check(near(now().length, 160.0) && near(now().loopEnd, 12.0), "a phrase of forty bars");

	board->setView(0.0, 40.0);
	const double before = board->view().start + 0.25 * (board->view().end - board->view().start);
	juce::MouseWheelDetails wheel{};
	wheel.deltaY = 0.2f;
	board->mouseWheelMove(mouse(*board, {0.25f * width, centre}, {}, juce::ModifierKeys::commandModifier, 0, false), wheel);
	const double after = board->view().start + 0.25 * (board->view().end - board->view().start);
	check(board->view().end - board->view().start < 39.0 && std::abs(before - after) < 1e-6, "zooming keeps the moment under the pointer");

	const bool capture = juce::SystemStats::getEnvironmentVariable("GRM_PHRASE_PREVIEW", "") == "1";
	if (capture)
	{
		processor->edits().beginSequence();
		auto p = now();
		instrument::PhraseEdit::resize(p, 32.0);
		p.loop = true;
		p.loopStart = 0.0;
		p.loopEnd = 32.0;
		p.notes = {{0.0, 14.0, 36, 0.8f}, {14.0, 2.0, 38, 0.9f}, {15.5, 12.5, 36, 0.8f}, {29.0, 1.0, 43, 1.0f}, {30.0, 2.0, 41, 0.7f}};
		p.curve(instrument::LfoVowel) = {{0.0, 0.1f, 0.4f}, {4.0, 0.9f}, {6.0, 0.3f, -0.5f}, {10.0, 0.75f}, {12.0, 0.2f}, {16.0, 0.95f, 0.6f}, {24.0, 0.15f}, {28.0, 0.8f}, {32.0, 0.1f}};
		p.curve(instrument::LfoMouth) = {{0.0, 0.6f}, {8.0, 0.2f}, {20.0, 0.9f}, {32.0, 0.6f}};
		p.enabled = true;
		p.arrange();
		data.phrases.set(0, 0, p);
		processor->edits().endSequence();
		board->show(0, 0, board->view(), juce::Colour(ui::Palette{}.terracotta));
		board->fit();
		preview(editor, "phrase-editor-100.png");
		editor.setSize(2730, 1438);
		preview(editor, "phrase-editor-175.png");
		editor.setSize(1560, 822);
		if (auto *tall = findVisible<IconButton>(editor, [](const IconButton &b) { return b.getShownIcon() == ui::IconId::caretUp && b.getParentComponent()->getName() == "Phrase editor"; }))
			tall->triggerClick();
		flushChanges();
		lanes->setSelectedId(1, juce::sendNotificationSync);
		board->keyPressed(juce::KeyPress(juce::KeyPress::escapeKey));
		preview(editor, "phrase-editor-tall.png");
		lanes->setSelectedId(instrument::LfoVowel + 1, juce::sendNotificationSync);
	}

	// A take: the processor plays, a controller moves the vowel, the editor writes it.
	{
		length->setText("4", juce::sendNotificationSync);
		auto *record = named<IconButton>(editor, "Phrase record");
		check(record != nullptr, "the record button");
		if (record == nullptr)
			return 1;
		const auto before = now();
		constexpr double rate = 48000.0;
		processor->setRateAndBufferSizeDetails(rate, 480);
		processor->prepareToPlay(rate, 480);
		auto &midi = processor->getMidiLearnManager();
		int index = 0;
		for (const auto &def : instrument::ParameterRegistry::definitions())
		{
			if (def.id == instrument::ParameterRegistry::modulePrefix(0) + instrument::ParameterRegistry::lfoTargetSuffix(instrument::LfoVowel))
				midi.setMappedCC(index, 20);
			++index;
		}
		record->setToggleState(true, juce::dontSendNotification);
		record->onClick();
		data.isPlaying.store(true);
		juce::AudioBuffer<float> audio(processor->getTotalNumOutputChannels(), 480);
		for (int block = 0; block < 300; ++block)
		{
			juce::MidiBuffer messages;
			if (block >= 60 && block < 160)
				messages.addEvent(juce::MidiMessage::controllerEvent(1, 20, block - 60), 100);
			processor->processBlock(audio, messages);
		}
		record->setToggleState(false, juce::dontSendNotification);
		record->onClick();
		data.isPlaying.store(false);
		const auto taken = now();
		// Blocks 60 to 160 at 120 BPM: quarters 1.2 to 3.2.
		check(std::abs(Phrase::valueAt(taken.curve(instrument::LfoVowel), 2.2, false) - 50.0f / 127.0f) < 0.03f, "a MIDI controller is recorded in the curve");
		processor->edits().move(false);
		check(now() == before, "one undo takes the whole take back");
	}

	const auto framing = board->view();
	button(editor, "Close")->onClick();
	check(!named<PhraseCanvas>(editor, "Phrase canvas") && data.phrases.enabled(0, 0), "closing keeps the phrase playing");
	if (capture)
		preview(editor, "phrase-preview.png");
	dragMouse(*sequencer, {400.0f, 70.0f}, {400.0f, 70.0f});
	board = named<PhraseCanvas>(editor, "Phrase canvas");
	check(board && (capture || (near(board->view().start, framing.start) && near(board->view().end, framing.end))) && board->view().lane == framing.lane,
		  "a click on the preview finds the same framing");
	button(editor, "Steps")->onClick();
	check(!data.phrases.enabled(0, 0) && !now().curve(instrument::LfoVowel).empty(), "the steps come back and the phrase is kept");

	// Steps become notes: a held step, a slide and a plain one, in each bar.
	auto &steps = data.steps(1);
	steps[0].gate.store(true);
	steps[0].slide.store(true);
	steps[4].gate.store(true);
	steps[4].hold.store(true);
	steps[8].gate.store(true);
	const auto written = instrument::PhraseEdit::fromSteps(steps, data.grid(), 60);
	check(written.notes.size() == 12 && near(written.notes[0].length, 0.375) && near(written.notes[1].length, 1.0), "a track's steps written as a phrase");
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
