// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/EditorHarness.hpp"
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
	return passed ? 0 : 1;
}
