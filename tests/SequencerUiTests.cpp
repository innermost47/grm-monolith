// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/EditorHarness.hpp"
#include "core/PhraseEdit.h"
#include "widgets/LanePhrase.h"
#include "widgets/PhraseEditor.h"
#include "widgets/RollPicker.h"
#include "widgets/StepPages.h"
#include "widgets/TrackLane.h"

// The sequencer under the hand: its pages, its steps, and the way a phrase is written.
namespace
{
	using namespace grmtest::editor;
	using namespace instrument;

	struct Window
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("grm-sequencer"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		SequencerData &data = processor->getSequencerData();

		Window()
		{
			openAside(*editor);
			showView(*processor, *editor, MainView::Overview);
		}
		StepPages &pages() const { return *named<StepPages>(*editor, "Step pages"); }
		TrackLane &lane(int module) const { return *named<TrackLane>(*editor, "m" + juce::String(module + 1) + "_track"); }
		void click(juce::Component &on, juce::Point<float> at) const
		{
			dragMouse(on, at, at);
			frames(*editor);
		}
	};
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	Window w;
	auto &data = w.data;
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};

	auto &pages = w.pages();
	check(pages.count() == 1 && pages.first() == 0, "one page at first");
	w.click(pages, pages.addBounds().getCentre());
	check(data.grid().barCount() == 2 && pages.count() == 2 && pages.first() == SEQ_STEPS, "the last button adds one, and shows it");
	auto &lane = w.lane(1);
	dragMouse(lane, lane.strokeAt(SEQ_STEPS + 2), lane.strokeAt(SEQ_STEPS + 2));
	check(data.steps(1)[SEQ_STEPS + 2].gate.load() && !data.steps(1)[2].gate.load(), "its steps are written there");
	w.click(pages, pages.pageBounds(0).getCentre());
	check(pages.first() == 0, "a click on a page shows it");
	check(w.processor->edits().move(false) && w.processor->edits().move(false), "two changes to undo");
	frames(*w.editor);
	check(data.grid().barCount() == 1 && pages.count() == 1, "undo takes the page away");

	w.click(pages, pages.addBounds().getCentre());
	w.click(pages, pages.pageBounds(0).getCentre());
	w.processor->releaseResources(); // the audio is the test's alone
	const auto playhead = [&](int step)
	{
		data.isPlaying.store(true);
		data.playingPattern.store(0);
		data.currentStep.store(step);
		frames(*w.editor, 1);
		return pages.first();
	};
	check(playhead(3) == 0 && playhead(SEQ_STEPS) == SEQ_STEPS && playhead(0) == 0, "the pages follow the playhead");
	check(press(*w.editor, "Pages follow") == true, "it can be asked not to");
	w.processor->viewState().pagesFollow.store(false);
	check(playhead(SEQ_STEPS + 1) == 0, "then the page stays");
	data.selectPattern(3);
	frames(*w.editor);
	check(pages.count() == 1, "another pattern has its own pages");

	auto &step = data.steps(1)[4];
	const auto field = lane.field(4);
	const auto near = [](float a, float b) { return std::abs(a - b) < 0.03f; };
	const auto at = [&field](float height) { return juce::Point<float>(field.getCentreX(), field.getBottom() - height * field.getHeight()); };
	w.click(lane, at(0.8f));
	check(step.gate.load() && near(step.strikeZone.load(), 0.8f), "a note stands where the click was");
	dragMouse(lane, at(0.8f), at(0.8f), 0, 2);
	check(step.gate.load(), "a double click on an empty place writes one");
	w.click(lane, at(0.8f));
	check(step.gate.load() && !step.slide.load() && near(step.strikeZone.load(), 0.8f), "a click on it changes nothing");
	w.click(lane, at(0.1f));
	check(step.gate.load() && !step.slide.load() && near(step.strikeZone.load(), 0.1f), "a click elsewhere brings it there");
	dragMouse(lane, at(0.1f), at(0.6f));
	check(near(step.strikeZone.load(), 0.6f) && !step.slide.load(), "it follows the hand");
	w.click(lane, lane.slideBounds(4).getCentre());
	check(step.slide.load() && step.gate.load() && near(step.strikeZone.load(), 0.6f), "its letter makes it slide");
	w.click(lane, lane.slideBounds(4).getCentre());
	check(!step.slide.load() && step.gate.load(), "and no more");
	const auto away = at(0.6f);
	dragMouse(lane, away, away, 0, 1);
	dragMouse(lane, away, away, 0, 2);
	check(!step.gate.load(), "a double click removes it");
	check(w.processor->edits().move(false) && step.gate.load(), "undo brings it back");

	check(press(*w.editor, "m2_phrase") && named<RollPicker>(*w.editor, "Rolls") == nullptr, "the roll of a track opens");
	check(press(*w.editor, "Roll") && named<RollPicker>(*w.editor, "Rolls") != nullptr, "the ways to write are there to choose");
	check(press(*w.editor, "Use Piano roll") && named<RollPicker>(*w.editor, "Rolls") == nullptr && w.processor->viewState().roll[1].load() == 0, "one is taken, the phrase is back");
	named<PhraseEditor>(*w.editor, "Phrase editor")->close();

	auto phrase = data.phrases.edit(3, 1);
	phrase.enabled = true;
	phrase.automates = false;
	phrase.notes = {{0.0, 4.0, 60, 0.8f}};
	phrase.length = phrase.loopEnd = 16.0;
	data.phrases.set(3, 1, phrase);
	frames(*w.editor);
	auto *written = named<LanePhrase>(*w.editor, "m2_lane_phrase");
	check(written != nullptr && named<PhraseEditor>(*w.editor, "Phrase editor") == nullptr, "a phrase is in its lane");
	if (written == nullptr)
		return 1;
	const auto notes = [&] { return data.phrases.edit(3, 1).notes; };
	auto &roll = written->board();
	const auto frame = roll.getFrame();
	const juce::Point<float> free{frame.x(8.1), frame.row(63).getCentreY()};
	dragMouse(roll, free, free, 0, 2);
	check(notes().size() == 2 && notes()[1].note == 63 && notes()[1].start == 8.0, "a double click writes a note there");
	const auto last = roll.getFrame().bounds(notes()[1]).getCentre();
	dragMouse(roll, last, last, 0, 2);
	check(notes().size() == 1, "and removes one");
	roll.mouseWheelMove(mouse(roll, free, free, juce::ModifierKeys(juce::ModifierKeys::ctrlModifier), 0, false), {0.0f, 1.0f, false, false, false});
	const auto &view = written->getSheet().view();
	check(view.end - view.start < 16.0 && press(*written, "m2_fit_phrase") && view.end - view.start >= 16.0, "it zooms, and one button shows it all again");
	written->write(instrument::LfoHardness);
	auto &curve = written->board();
	dragMouse(curve, {20.0f, 40.0f}, {200.0f, 10.0f});
	check(!data.phrases.edit(3, 1).curve(instrument::LfoHardness).empty() && notes().size() == 1, "a curve is drawn there too");
	check(press(*written, "m2_open_roll") && named<PhraseEditor>(*w.editor, "Phrase editor") != nullptr && named<PhraseCurve>(*w.editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoHardness))) != nullptr,
		  "its corner opens the roll, with that curve");
	return passed ? 0 : 1;
}
