// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/EditorHarness.hpp"
#include "widgets/StepPages.h"
#include "widgets/TrackLane.h"

// The sequencer under the hand: its pages.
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
	return passed ? 0 : 1;
}
