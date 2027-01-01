// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
// The sequencer shows every track or one of them alone, and the view above it goes its own way (SEQ-VIEW). With the clicks of an artist.
#include "support/stage/EditorHarness.hpp"
#include "core/projects/ViewMemory.h"
#include "widgets/modules/ModuleTabs.h"
#include "widgets/rolls/RollOffer.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/sequencer/tracks/TrackStack.h"

using namespace grmtest::editor;
using namespace instrument;

namespace
{
	int failures = 0;

	void check(bool condition, const juce::String &what)
	{
		std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", what.toRawUTF8());
		failures += !condition;
	}

	struct Stage
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("one-track"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		ViewState &view = processor->viewState();

		Stage()
		{
			openAside(*editor);
			editor->setSize(1500, 940);
			showView(*processor, *editor, MainView::Overview);
		}
		bool click(juce::Component *on) const
		{
			const bool sent = on != nullptr && on->isShowing() && clickWindow(*on, on->getLocalBounds().toFloat().getCentre(), 1);
			frames(*editor, 2);
			return sent;
		}
		bool every() const { return click(named<juce::Button>(*editor, "One track")); }
		ModuleTabs *tabs() const { return named<ModuleTabs>(*editor, "Track tabs"); }
		bool tab(int track) const { return tabs() != nullptr && click(named<juce::Button>(*tabs(), MODULE_NAMES[track])); }
		TrackLane *lane(int track) const { return named<TrackLane>(*editor, "m" + juce::String(track + 1) + "_track"); }
		bool deep(int track) const { return lane(track) != nullptr && lane(track)->getCurves() != nullptr; }
		PhraseEditor *roll() const { auto *one = named<PhraseEditor>(*editor, "Phrase editor"); return one != nullptr && one->isOpen() ? one : nullptr; }
		// What the sequencer shows: every track, the steps of one, or its roll.
		juce::String says() const
		{
			if (const auto *open = roll())
				return "roll " + juce::String(open->openedTrack() + 1);
			for (int t = 0; t < NUM_MODULES; ++t)
				if (deep(t))
					return "steps " + juce::String(t + 1);
			return "every";
		}
		void shows(const char *wanted, const char *what) const { check(says() == wanted, juce::String(what) + ": " + says()); }
	};
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	Stage d;
	d.shows("every", "at first, every track");
	check(d.tabs() == nullptr, "nothing chooses between tracks that are all there");
	check(d.every(), "the button is there in Overview");
	d.shows("steps 1", "one click, one track alone");
	check(d.tab(1), "its tabs are beside it");
	d.shows("steps 2", "a tab shows another track");
	check(d.view.module.load() == 1, "in Overview, the module goes with it");

	// Nothing is chosen on this track yet: the cards of its rolls have the place of its steps.
	auto &data = d.processor->getSequencerData();
	const auto cards = [&] { return named<RollPicker>(*d.editor, "Rolls"); };
	const auto offers = [&](const juce::String &kind) { return cards() != nullptr && named<juce::Button>(*cards(), "Use " + kind) != nullptr; };
	preview(*d.editor, "sequencer-one-track.png");
	const auto *last = named<juce::Button>(*cards(), "Use Paint roll");
	check(cards()->getWidth() - cards()->getLocalArea(last, last->getLocalBounds()).getRight() < 40, "the cards have the whole width");
	check(offers("Steps") && offers("Piano roll") && offers("Drone roll") && offers("Paint roll") && !offers("Flute roll") && !offers("Voice roll") && !offers("Strings roll"), "a track that has no roll yet shows the cards of those it can take");
	check(named<RollOffer>(*d.editor, "m2_rolls") == nullptr && !d.lane(1)->getCurves()->isShowing(), "without their names twice, nor curves of steps that are not there");
	bool readable = true;
	for (const auto &[wide, high, docked] : {std::tuple{900, 560, false}, {1000, 1300, false}, {600, 320, true}, {1900, 800, true}})
	{
		d.view.mixer.store(docked);
		d.view.keyboard.store(docked);
		d.view.stepsHeight.store(docked ? 1 : 0);
		d.editor->setSize(wide, high);
		frames(*d.editor, 2);
		const bool names = named<RollOffer>(*d.editor, "m2_rolls") != nullptr;
		readable &= (cards() != nullptr) != names && (cards() == nullptr || (offers("Steps") && offers("Paint roll")));
	}
	check(!d.lane(1)->getLoop().isShowing(), "with no dial for the length of nothing");
	check(readable, "in any window, either the cards or their names");
	d.view.mixer.store(false);
	d.view.keyboard.store(false);
	d.view.stepsHeight.store(0);
	d.editor->setSize(1500, 940);
	frames(*d.editor, 2);
	auto *slots = named<PatternKeys>(*d.editor, "m2_patterns");
	const auto slot = [&](int which)
	{
		const auto at = slots->getRow().slotBounds(which).getCentre();
		clickWindow(slots->getRow(), at, 1);
		frames(*d.editor, 2);
	};
	slot(3);
	check(data.shown(1).pattern == 3 && cards() != nullptr, "another pattern can be chosen over the cards, which is blank too");
	slot(0);
	check(data.shown(1).pattern == 0 && cards() != nullptr, "and the first again");
	clickWindow(*d.lane(1), {1100.0f, 20.0f}, 1);
	frames(*d.editor, 2);
	check(!data.isEdited(data.shown(1)) && cards() != nullptr, "beside them, a click writes no step");
	check(d.click(named<juce::Button>(*d.editor, "Use Piano roll")), "a card is taken");
	d.shows("roll 2", "and its roll opens, still alone");
	d.processor->edits().move(false);
	frames(*d.editor, 2);
	check(cards() != nullptr && !data.choseRoll(data.shown(1)), "undone, the cards are back: " + d.says());
	check(d.click(named<juce::Button>(*d.editor, "Use Steps")) && cards() == nullptr && d.lane(1)->getLoop().isShowing() && d.lane(1)->getCurves()->isShowing(), "steps are taken, and they are there with their curves");
	preview(*d.editor, "sequencer-one-track-steps.png");

	// Focus and the sequencer leave each other alone.
	showView(*d.processor, *d.editor, MainView::Focus, 1);
	d.shows("steps 2", "Focus opens without touching it");
	d.view.module.store(3);
	frames(*d.editor, 2);
	d.shows("steps 2", "another module in Focus leaves the track");
	check(d.tab(0) && d.view.module.load() == 3, "another track leaves the module");
	d.shows("steps 1", "the track is the one that was asked");
	preview(*d.editor, "sequencer-focus-apart.png");
	check(d.every(), "the button is there in Focus");
	d.shows("every", "every track, under Focus too");
	d.every();
	showView(*d.processor, *d.editor, MainView::Overview, 3);
	d.shows("steps 1", "back in Overview it is as it was left");

	// A roll that is opened from every track gives them back; one that is opened from its steps does too, since it would come back at once.
	d.every();
	enterRoll(*d.editor, 2);
	d.shows("roll 3", "a roll is a track alone");
	d.click(named<juce::Button>(*d.editor, "One track"));
	d.shows("every", "the same button goes back to them all");
	check(d.view.track.load() == 2, "on the track it came from");
	enterRoll(*d.editor, 2);
	d.tab(1);
	d.shows("steps 2", "from a roll that was opened from them all, a tab keeps one track");
	d.every();
	d.shows("every", "and the button gives them all back");
	d.view.chooseTrack(2);
	d.every();
	d.shows("roll 3", "alone, a track shows the roll it has");
	d.tab(1);
	d.shows("steps 2", "the next one plays its steps");
	d.tab(2);
	d.shows("roll 3", "and the roll is back with its track");
	d.roll()->close();
	frames(*d.editor, 2);
	d.shows("every", "closed by hand, it does not come back by itself");

	// A roll that gives way to steps, while its track is alone.
	d.every();
	press(*d.editor, "Roll");
	frames(*d.editor);
	check(press(*d.editor, "Use Steps"), "its steps are there to choose");
	frames(*d.editor, 2);
	check(d.says() == "steps 3" || d.says() == "every", "what is shown is its steps: " + d.says());

	// A session.
	d.view.oneTrack.store(true);
	d.view.chooseTrack(1);
	d.view.module.store(1);
	const auto now = ViewMemory::toXml(d.view);
	const auto into = [](const juce::XmlElement &xml, ViewState &state) { ViewMemory::fromXml(xml, state); };
	const auto again = std::make_unique<ViewState>(), older = std::make_unique<ViewState>(), oldest = std::make_unique<ViewState>();
	into(*now, *again);
	check(again->oneTrack.load() && again->track.load() == 1, "a session keeps the track that is alone");
	juce::XmlElement old(*now);
	old.removeAttribute("track");
	old.removeAttribute("oneTrack");
	old.setAttribute("module", 2);
	old.setAttribute("view", static_cast<int>(MainView::Focus));
	old.setAttribute("trackDetail", 1);
	into(old, *older);
	check(older->oneTrack.load() && older->track.load() == 2, "a session of before that was in Focus shows the same track");
	old.setAttribute("view", static_cast<int>(MainView::Overview));
	into(old, *oldest);
	check(!oldest->oneTrack.load() && oldest->track.load() == 2, "and one that was in Overview shows them all");

	// Folded away, then back; a small window; while it plays.
	d.processor->getSequencerData().isPlaying.store(true);
	frames(*d.editor, 2);
	d.view.sequencer.store(false);
	frames(*d.editor, 2);
	d.view.sequencer.store(true);
	frames(*d.editor, 2);
	d.shows("steps 2", "put away and brought back, it is the same");
	bool inside = true;
	for (const auto &[wide, high] : {std::pair{900, 560}, {1000, 1300}, {1900, 800}})
	{
		d.editor->setSize(wide, high);
		frames(*d.editor, 2);
		auto *tabs = d.tabs();
		auto *button = named<juce::Button>(*d.editor, "One track");
		inside &= tabs != nullptr && button != nullptr && tabs->getWidth() > 60 && d.editor->getScreenBounds().contains(tabs->getScreenBounds()) && !tabs->getScreenBounds().intersects(button->getScreenBounds()) && d.editor->getScreenBounds().contains(button->getScreenBounds());
	}
	check(inside, "in any window, its tabs and its button have room");
	d.processor->getSequencerData().isPlaying.store(false);
	std::printf("%d failures\n", failures);
	return failures != 0;
}
