// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/drums/DrumId.hpp"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringSet.hpp"
#include "support/stage/EditorHarness.hpp"
#include "style/IconLibrary.h"
#include "style/TextWidth.h"
#include "widgets/shell/FoldButton.h"
#include "widgets/mix/MixerStrip.h"
#include "widgets/sequencer/SequencerDock.h"
#include <cstdio>
#include <memory>

using namespace grmtest::editor;
using namespace instrument;

// The tracks of the sequencer, opened and folded by their left, all at once from the header, and the steps that are written on one
// that is folded: with the clicks of an artist, sent to the window.
namespace
{
	struct Bench
	{
		std::unique_ptr<GrmMonolithAudioProcessor> processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("fold-ui"));
		std::unique_ptr<GrmMonolithPluginEditor> editor = std::make_unique<GrmMonolithPluginEditor>(*processor);
		juce::AudioProcessorValueTreeState &state = processor->getAPVTS();
		SequencerData &data = processor->getSequencerData();
		ViewState &view = processor->viewState();

		Bench()
		{
			openAside(*editor);
			data.clearAll();
			showView(*processor, *editor, MainView::Overview);
		}
		static juce::String id(int module, const char *suffix) { return "m" + juce::String(module + 1) + "_" + suffix; }
		SequencerDock &dock() const { return *named<SequencerDock>(*editor, "Sequencer dock"); }
		TrackLane *lane(int module) const { return named<TrackLane>(*editor, id(module, "track")); }
		TrackLine *line(int module) const { return named<TrackLine>(*editor, id(module, "line")); }
		juce::Viewport &scroll() const { return *findVisible<juce::Viewport>(*named<TrackStack>(*editor, "Tracks"), [](const auto &) { return true; }); }

		// Which tracks are open: one letter each, a capital for the chosen one.
		juce::String says() const
		{
			juce::String all;
			for (int m = 0; m < TrackStack::COUNT; ++m)
			{
				const bool open = lane(m) != nullptr;
				if (open == (line(m) != nullptr))
					return "both or none";
				all << (open ? (view.track.load() == m ? "O" : "o") : view.track.load() == m ? "L" : "l");
			}
			return all;
		}
		bool click(juce::Component *on, juce::Point<float> at, int clicks = 1, int finger = juce::ModifierKeys::leftButtonModifier) const
		{
			const bool sent = on != nullptr && clickWindow(*on, at, clicks, finger);
			frames(*editor);
			return sent;
		}
		bool click(juce::Component *on) const { return on != nullptr && click(on, on->getLocalBounds().toFloat().getCentre()); }
		bool fold(int module) const { return click(named<FoldButton>(*editor, id(module, "track_fold"))); }
		bool inSteps(int module) const
		{
			frames(*editor);
			return lane(module) != nullptr && click(named<juce::Button>(*lane(module), "Use Steps")) && lane(module)->getLoop().isShowing();
		}
		bool all(const char *button) const { return click(named<IconButton>(*editor, button)); }
		bool step(int module, int index, int clicks = 1, int finger = juce::ModifierKeys::leftButtonModifier) const
		{
			auto *on = line(module);
			return on != nullptr && click(&on->getGlance(), on->getGlance().cell(index).getCentre(), clicks, finger);
		}
		std::vector<int> lit(int module) const
		{
			std::vector<int> found;
			for (int s = 0; s < data.trackGrid(module).count(); ++s)
				if (data.steps(module)[static_cast<std::size_t>(s)].gate.load())
					found.push_back(s);
			return found;
		}
		bool strip(int module) const
		{
			auto *one = named<MixerStrip>(*editor, id(module, "strip"));
			return one != nullptr && click(one, {static_cast<float>(one->getWidth()) * 0.5f, one->getHeight() >= MixerStrip::STANDING_FROM ? static_cast<float>(one->getHeight()) - 12.0f : 12.0f});
		}
		// Every track is whole, none covers another, and the last one can be reached.
		bool tidy() const
		{
			int bottom = 0;
			for (int m = 0; m < TrackStack::COUNT; ++m)
			{
				const auto *one = lane(m) != nullptr ? static_cast<const juce::Component *>(lane(m)) : line(m);
				if (one == nullptr || one->getY() < bottom || one->getHeight() < (lane(m) != nullptr ? 66 : 26) || one->getRight() > scroll().getViewWidth())
					return false;
				bottom = one->getBottom();
			}
			return bottom <= scroll().getViewedComponent()->getHeight() && scroll().getViewedComponent()->getHeight() <= juce::jmax(scroll().getHeight(), bottom);
		}
		bool inSight(int module) const
		{
			const auto *one = lane(module) != nullptr ? static_cast<const juce::Component *>(lane(module)) : line(module);
			const auto seen = scroll().getViewArea();
			return one != nullptr && one->getY() >= seen.getY() && (one->getBottom() <= seen.getBottom() || one->getHeight() > seen.getHeight());
		}
	};
	using Steps = std::vector<int>;
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	Bench b;
	auto &data = b.data;
	auto &view = b.view;
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto says = [&](const char *wanted) { return held(b.says() == wanted, __LINE__) || (std::printf("    %s, not %s\n", b.says().toRawUTF8(), wanted), false); };

	// One after the other.
	check(says("Olll") && b.tidy(), "the track of the module is open to begin with, the others are folded");
	const int usual = b.dock().getHeight();
	check(b.fold(1) && says("oOll") && b.dock().getHeight() > usual && b.tidy(), "the left of a line opens its track and chooses it, the first one stays open");
	check(b.fold(0) && says("lOll") && b.dock().getHeight() == usual, "the left of an open track folds it, and chooses nothing");
	check(b.fold(3) && b.fold(0) && says("Oolo"), "as many as wanted");
	check(b.fold(1) && b.fold(3) && b.fold(0) && says("Llll") && b.dock().getHeight() < usual && b.tidy(), "all of them folded, the view has the room");
	check(b.click(b.line(2), {static_cast<float>(b.line(2)->getWidth()) - 5.0f, 5.0f}) && says("llLl"), "elsewhere on a line, a click only chooses it");
	bool letters = true;
	int badgeEdge = -1;
	for (int m = 0; m < NUM_MODULES; ++m)
	{
		auto *fold = named<FoldButton>(*b.editor, Bench::id(m, "track_fold"));
		if (!fold)
		{
			letters = false;
			continue;
		}
		const auto icon = static_cast<ui::IconId>(static_cast<int>(ui::IconId::trackAlpha) + m);
		letters &= IconLibrary::getInstance().isLoaded(icon) && fold->getTooltip().contains(MODULE_NAMES[m]);
		if (badgeEdge < 0)
			badgeEdge = fold->nameEnd();
		letters &= fold->nameEnd() == badgeEdge;
		const juce::Font font{juce::FontOptions(ui::Typography{}.regular)};
		const int width = fold->getRight() - badgeEdge - 2;
		letters &= width >= ui::textWidth(font, "(dayan)") && fold->getHeight() >= 2 * font.getHeight();
	}
	check(letters, "the four Greek badges align, keep their names in the tooltip and leave two lines for Tabla (dayan)");
	check(b.click(named<IconButton>(*b.editor, "m2_mute")) && data.tracks[1].mute.load() && says("llLl") && b.click(named<IconButton>(*b.editor, "m2_mute")), "its keys choose nothing and open nothing");

	// All at once.
	check(b.all("Unfold tracks") && b.tidy() && b.says().toLowerCase() == "oooo" && !named<IconButton>(*b.editor, "Unfold tracks")->isEnabled(), "a button opens every track");
	check(b.all("Fold tracks") && b.tidy() && b.says().toLowerCase() == "llll" && !named<IconButton>(*b.editor, "Fold tracks")->isEnabled() && named<IconButton>(*b.editor, "Unfold tracks")->isEnabled(), "another folds them all");

	// A module that is chosen elsewhere.
	view.mixer.store(true);
	view.view.store(static_cast<int>(MainView::Look)); // the window lays itself out again
	frames(*b.editor);
	showView(*b.processor, *b.editor, MainView::Overview);
	check(b.strip(1) && says("lLll"), "all folded, a strip of the mixer opens nothing");
	b.fold(1);
	check(says("lOll") && b.strip(2) && says("llOl"), "one alone is open: it is that of the strip that is clicked");
	b.fold(0);
	const int two = b.dock().getHeight();
	check(says("Olol") && b.strip(3) && says("oloL") && b.dock().getHeight() == two, "several are open: nothing moves");

	// Writing in the second of two open tracks.
	{
		set(b.state, "m3_geom", static_cast<float>(GEOM_STRING)); // a module that is off has no steps to show
		frames(*b.editor);
		auto *lane = b.lane(2);
		check(b.inSteps(2), "the card of its steps is taken");
		const int top = lane->getY();
		check(b.click(lane, lane->field(3).getCentre()) && b.lit(2) == Steps{3} && b.says() == "olOl" && b.lane(2) == lane && lane->getY() == top && lane->isChosen() && !b.lane(0)->isChosen(), "a step on another open track chooses it, and nothing moves");
		check(b.click(named<IconButton>(*b.editor, "m1_mute")) && b.says() == "olOl" && b.click(named<IconButton>(*b.editor, "m1_mute")), "its mute does not");
		dragMouse(*lane, lane->strokeAt(2), lane->strokeAt(5), juce::ModifierKeys::shiftModifier);
		frames(*b.editor);
		b.fold(2);
		view.module.store(2);
		frames(*b.editor);
		const bool kept = b.dock().keyPressed(juce::KeyPress(juce::KeyPress::deleteKey)) && question(*b.editor) == nullptr && b.lit(2) == Steps{3};
		check(kept, "folded, its steps are not selected any more: Delete takes nothing that is out of sight");
	}
	view.mixer.store(false);

	// Steps, on a line.
	data.clearAll();
	b.all("Fold tracks");
	b.click(b.line(0), {static_cast<float>(b.line(0)->getWidth()) - 5.0f, 5.0f});
	const auto &second = data.steps(1);
	check(b.step(1, 4) && b.lit(1) == Steps{4} && says("lLll") && second[4].strikeZone.load() == SEQ_ARTICULATION_INHERIT, "a click on a line writes a step where the module strikes, chooses the track and folds nothing out");
	check(b.line(1)->getGlance().getMarks().size() == 1, "it is seen at once");
	check(b.step(1, 6) && b.step(1, 6) && b.lit(1) == Steps{4, 6} && question(*b.editor) == nullptr, "a click on a step that is written changes nothing");
	check(b.step(1, 9, 2) && b.lit(1) == Steps{4, 6, 9} && question(*b.editor) == nullptr, "a double click on an empty place leaves its step");
	b.processor->preferences().askForDetails(true);
	check(b.step(1, 4, 2) && b.lit(1) == Steps{4, 6, 9} && question(*b.editor) != nullptr && answer(*b.editor) && b.lit(1) == Steps{6, 9}, "a double click on a step asks, then removes it");
	check(b.step(1, 0, 1, juce::ModifierKeys::rightButtonModifier) && b.lit(1) == Steps{6, 9}, "a right click writes nothing");
	check(b.step(1, 0) && b.lit(1) == Steps{0, 6, 9} && press(*b.editor, "Undo") && b.lit(1) == Steps{6, 9} && press(*b.editor, "Redo") && b.lit(1) == Steps{0, 6, 9} && says("lLll"), "undone, and done again");
	auto *framing = named<IconButton>(*b.editor, "Select notes");
	framing->setToggleState(true, juce::sendNotificationSync);
	check(b.step(2, 5) && b.lit(2).empty() && says("llLl"), "with the tool that selects, a line is only chosen");
	framing->setToggleState(false, juce::sendNotificationSync);

	// Its whole sequence is under the clipboard.
	b.click(b.line(1), {static_cast<float>(b.line(1)->getWidth()) - 5.0f, 5.0f});
	const auto key = [&](int code) { return b.dock().keyPressed(juce::KeyPress(code, juce::ModifierKeys::commandModifier, 0)); };
	const bool copied = key('C') && b.click(b.line(3), {static_cast<float>(b.line(3)->getWidth()) - 5.0f, 5.0f}) && key('V');
	check(copied && b.lit(3) == Steps{0, 6, 9} && says("lllL"), "copied and pasted from one line to another");

	// More than one bar; another pattern.
	data.clearAll();
	b.fold(0);
	check(b.inSteps(0), "cleared, a track asks again how it is written");
	const auto arrows = [&](bool back, bool ahead)
	{
		auto *left = named<IconButton>(*b.editor, "m1_page_previous");
		auto *right = named<IconButton>(*b.editor, "m1_page_next");
		return left && right && left->isEnabled() == back && right->isEnabled() == ahead;
	};
	check(arrows(false, false), "both arrows are dim on a single page");
	const auto original = data.timing();
	auto dense = original;
	dense.meter = SequencerGrid::signature(5, 4);
	data.setTiming(dense);
	frames(*b.editor);
	auto &loop = b.lane(0)->getLoop();
	auto *ahead = named<IconButton>(loop, "m1_page_next");
	check(ahead && dragWindow(*ahead, ahead->getLocalBounds().toFloat().getCentre(), {-60.0f, 0.0f}) && loop.first() == 0, "releasing outside cancels the turn");
	check(arrows(false, true) && b.all("m1_page_next") && loop.first() == SEQ_STEPS && arrows(true, false) && data.trackGrid(0).barCount() == 1,
		  "a single long bar has a second page");
	data.setTiming(original);
	frames(*b.editor);
	check(arrows(false, false) && loop.first() == 0, "the arrows follow the grid");
	check(b.all("m1_bar_more") && arrows(true, false), "the new last page has only a way back");
	check(b.all("m1_page_previous") && loop.first() == 0 && arrows(false, true), "back to the first page");
	data.isPlaying.store(true);
	b.view.pagesFollow.store(false);
	check(b.all("m1_page_next") && loop.first() == data.trackGrid(0).barSteps() && arrows(true, false) && data.trackGrid(0).barCount() == 2,
		  "forward while playing changes only the page");
	data.isPlaying.store(false);
	b.view.pagesFollow.store(true);
	frames(*b.editor, 12);
	b.fold(0);
	const int far = data.trackGrid(0).barSteps() + 2;
	check(b.step(0, far) && b.lit(0) == Steps{far}, "a step in the second bar is in the second bar");
	b.fold(0);
	check(b.lane(0) != nullptr && b.lane(0)->getLoop().first() <= far && b.lane(0)->getLoop().end() > far && b.lane(0)->getLoop().first() > 0, "and that bar is in sight when the track opens");
	b.fold(0);
	const auto before = data.shown(0);
	data.show({data.editedScene.load(), 0, 2});
	frames(*b.editor, 12);
	check(b.step(0, 1) && b.lit(0) == Steps{1} && !(data.shown(0) == before), "it goes in the pattern that is shown");
	data.show(before);
	frames(*b.editor, 12);
	check(b.lit(0) == Steps{far}, "and not in the other one");

	// While it plays.
	data.isPlaying.store(true);
	frames(*b.editor, 12);
	check(b.step(0, 3) && b.lit(0) == Steps{3, far}, "and while it plays");
	data.isPlaying.store(false);

	// A drum has silent keys.
	set(b.state, "m3_geom", static_cast<float>(GEOM_MEMBRANE));
	set(b.state, "m3_exciter", static_cast<float>(ExciterStrike));
	set(b.state, "m3_keytrack", 0.0f);
	set(b.state, "m3_drum", static_cast<float>(DrumBayan));
	data.steps(2)[2].note.store(38);
	frames(*b.editor, 12);
	check(b.step(2, 2) && b.lit(2) == Steps{2} && data.steps(2)[2].note.load() != 38, "on a drum, a silent key gives way to the first that plays");

	// Nothing to write on a roll, nor on a tanpura that plays by itself.
	auto phrase = data.phrases.edit(data.shown(1));
	phrase.enabled = true;
	phrase.notes = {{0.0, 2.0, 60, 0.8f}};
	data.phrases.set(data.shown(1), phrase);
	frames(*b.editor, 12);
	auto *roll = b.line(1);
	check(roll != nullptr && b.click(&roll->getGlance()) && says("lLll") && data.phrases.edit(data.shown(1)).notes.size() == 1 && b.lit(1).empty(), "a track written in a roll is only chosen");
	set(b.state, "m4_geom", static_cast<float>(GEOM_STRING));
	set(b.state, "m4_exciter", static_cast<float>(ExciterPluck));
	set(b.state, "m4_string_set", static_cast<float>(Tanpura));
	set(b.state, "m4_tanpura_auto", 1.0f);
	frames(*b.editor, 12);
	const auto strings = b.lit(3);
	auto *alone = b.line(3);
	check(b.click(alone, {static_cast<float>(alone->getWidth()) * 0.7f, static_cast<float>(alone->getHeight()) * 0.5f}) && b.lit(3) == strings && b.view.module.load() == 3, "neither is a tanpura that plays by itself");

	// The piano on a folded line opens that track without unfolding it.
	const auto openFolded = [&](int module)
	{
		if (!b.click(named<IconButton>(*b.editor, Bench::id(module, "phrase"))))
			return false;
		auto *editor = named<PhraseEditor>(*b.editor, "Phrase editor");
		const bool right = editor && editor->openedTrack() == module && b.view.module.load() == module;
		return right && b.click(named<juce::Button>(*editor, "Close")) && b.line(module) != nullptr;
	};
	check(openFolded(1) && says("lLll") && data.phrases.edit(data.shown(1)).notes == phrase.notes, "a folded piano opens its notes and keeps every fold");
	check(openFolded(0) && says("Llll") && !data.phrases.enabled(data.shown(0)) && b.lit(0) == Steps{3, far}, "closing the choice keeps the steps intact");

	// The roll over them, then Focus.
	b.all("Unfold tracks");
	enterRoll(*b.editor, 1);
	check(named<IconButton>(*b.editor, "Fold tracks") == nullptr && named<TrackStack>(*b.editor, "Tracks") == nullptr, "under a roll there is nothing to fold");
	named<PhraseEditor>(*b.editor, "Phrase editor")->close();
	frames(*b.editor);
	check(b.says() == "oOoo" && named<IconButton>(*b.editor, "Fold tracks") != nullptr && b.tidy(), "closed, they are as they were");
	b.fold(2);
	view.chooseTrack(2);
	frames(*b.editor);
	auto *every = named<IconButton>(*b.editor, "One track");
	b.click(every);
	showView(*b.processor, *b.editor, MainView::Focus, 2);
	auto *deep = b.lane(2);
	check(deep != nullptr && deep->getCurves() != nullptr && b.lane(0) == nullptr && b.line(0) == nullptr && named<IconButton>(*b.editor, "Fold tracks") == nullptr, "alone, a track is open in detail whatever was folded, in Focus too");
	auto *arrow = named<FoldButton>(*b.editor, "m3_track_fold");
	b.click(arrow);
	check(b.lane(2) == deep && deep->getCurves() != nullptr, "and there is nothing to fold it with");
	b.click(every);
	check(b.says() == "ooLo" && b.tidy(), "every track again, each as it was");
	showView(*b.processor, *b.editor, MainView::Overview, 2);
	check(b.says() == "ooLo", "and in the other views");

	// Any size of window, with everything docked: what has no room scrolls.
	bool fits = true, scrolled = false;
	for (const int docked : {0, 1, 2}) // nothing, the mixer and the keyboard, an edge pulled down as far as it goes
		for (const auto &[wide, high] : {std::pair{600, 320}, {1560, 960}, {1900, 800}, {1000, 1300}})
			for (const int open : {0, 1, 2, 4})
			{
				view.keyboard.store(docked == 1);
				view.mixer.store(docked == 1);
				view.stepsHeight.store(docked == 2 ? 1 : 0);
				b.editor->setSize(wide, high);
				view.openTracks.store(OpenTracks::BY_HAND | ((1 << open) - 1));
				view.module.store(0);
				frames(*b.editor);
				if (b.scroll().getHeight() < 100 || !b.tidy())
				{
					fits = false;
					std::printf("    %dx%d, docked %d, %d open\n", wide, high, docked, open);
				}
				scrolled |= b.scroll().getViewedComponent()->getHeight() > b.scroll().getHeight();
			}
	check(fits && scrolled, "they fit any window, or scroll");
	b.editor->setSize(1560, 960);
	b.all("Unfold tracks");
	view.module.store(0);
	frames(*b.editor);
	check(b.inSight(0) && b.scroll().getViewedComponent()->getHeight() > b.scroll().getHeight(), "the first is in sight, not all of them are");
	view.module.store(3);
	frames(*b.editor);
	check(b.inSight(3), "the one that is chosen comes in sight");
	const int seen = b.scroll().getViewPositionY();
	auto *names = named<FoldButton>(*b.editor, "m4_track_fold");
	names->mouseWheelMove(mouse(*names, {5.0f, 5.0f}, {5.0f, 5.0f}, {}, 0, false), {0.0f, 0.5f, false, false, false});
	check(b.scroll().getViewPositionY() < seen, "the wheel scrolls over the names");
	const int offset = b.scroll().getViewPositionY();
	check(b.click(named<juce::Button>(*b.editor, "One track")) && b.lane(0) == nullptr &&
			  b.click(named<juce::Button>(*b.editor, "One track")) && b.scroll().getViewPositionY() == offset,
		  "returning from the track alone restores the scroll position");
	const int note = data.steps(0)[0].note.load();
	view.module.store(0);
	frames(*b.editor);
	const int still = b.scroll().getViewPositionY();
	b.lane(0)->mouseWheelMove(mouse(*b.lane(0), b.lane(0)->noteBounds(0).getCentre(), {}, {}, 0, false), {0.0f, 0.5f, false, false, false});
	check(b.scroll().getViewPositionY() == still && data.steps(0)[0].note.load() != note, "over a note, it moves the note");
	view.stepsHeight.store(0);

	// The edge: one height when they are open, one when they are all folded.
	view.openTracks.store(OpenTracks::AS_CHOSEN);
	view.module.store(0);
	frames(*b.editor);
	auto *edge = named<DockGrip>(*b.editor, "Sequencer dock edge");
	pullMouse(*edge, {0.0f, -100.0f});
	frames(*b.editor);
	const int open = b.dock().getHeight();
	b.all("Fold tracks");
	const int folded = b.dock().getHeight();
	pullMouse(*edge, {0.0f, -40.0f});
	frames(*b.editor);
	const int taller = b.dock().getHeight();
	check(folded < usual && taller == folded + 40 && b.tidy() && b.line(0)->getHeight() > 34, "folded, they have a height of their own, which can be pulled too");
	b.fold(0);
	check(open == usual + 100 && b.dock().getHeight() == open, "open again, the other one is back");

	// Closed and opened again.
	b.fold(2);
	const auto was = b.says();
	juce::MemoryBlock kept;
	b.processor->getStateInformation(kept);
	{
		Bench again;
		again.processor->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
		again.editor = std::make_unique<GrmMonolithPluginEditor>(*again.processor);
		openAside(*again.editor);
		frames(*again.editor);
		check(again.says() == was && again.dock().getHeight() == open && again.view.linesHeight.load() == taller, "a session finds them as they were left");
	}

	std::printf("[%s] tracks open and fold, and are written folded\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
