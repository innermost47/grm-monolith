// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/EditorHarness.hpp"
#include "core/drums/DrumConstants.hpp"
#include "core/modules/InstrumentBuilder.h"
#include "core/rolls/PhraseEdit.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/strings/StringSet.hpp"
#include "style/IconLibrary.h"
#include "core/sequencer/tracks/TrackBars.h"
#include "widgets/sequencer/tracks/LaneLoop.h"
#include "widgets/rolls/LanePhrase.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/rolls/phrase/PhraseKeys.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/sequencer/SequencerDock.h"
#include "widgets/sequencer/tracks/TrackLane.h"
#include "widgets/sequencer/tracks/TrackLine.h"

// The sequencer under the hand: the bars of its tracks, its steps, and the way a phrase is written.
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
		TrackLane &lane(int module) const // it opens, the others are lines
		{
			if (auto &view = processor->viewState(); view.track.load() != module)
			{
				view.chooseTrack(module);
				frames(*editor);
			}
			return *named<TrackLane>(*editor, "m" + juce::String(module + 1) + "_track");
		}
		bool lined(int module) const { return named<TrackLine>(*editor, "m" + juce::String(module + 1) + "_line") != nullptr; }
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

	// Every button of a row has its drawing in its middle.
	bool centred = true;
	for (const auto &entry : ICON_FILES)
		if (const auto *icon = IconLibrary::getInstance().find(entry.file))
		{
			const auto off = icon->outline.getBounds().getCentre() - icon->canvas.getCentre();
			if (entry.id != IconId::play /* a triangle hangs by its weight */ && off.getDistanceFromOrigin() > 0.08f * icon->canvas.getWidth())
			{
				std::printf("    %s is off by %.0f, %.0f\n", entry.file, off.x, off.y);
				centred = false;
			}
		}
	check(centred, "every icon stands in the middle of its button");

	// Each track has its bars, and a dial that turns with them.
	auto &sounds = w.processor->getAPVTS();
	set(sounds, "m2_geom", static_cast<float>(GEOM_STRING)); // a module that is off has no steps to show
	set(sounds, "m2_exciter", static_cast<float>(ExciterPluck));
	auto &lane = w.lane(1);
	frames(*w.editor);
	const auto inSteps = [&] { const bool chosen = press(lane, "Use Steps"); frames(*w.editor); return chosen && !press(lane, "Use Steps"); };
	check(inSteps(), "the card of the steps is taken, and the cards are gone");
	auto &loop = lane.getLoop();
	auto &dial = loop.getDial();
	const auto bars = [&](int track) { return TrackBars::count(data, track); };
	check(bars(1) == 1 && loop.first() == 0 && dial.shown().bars == 1, "one bar at first");
	const bool added = press(*w.editor, "m2_bar_more");
	frames(*w.editor);
	check(added && bars(1) == 2 && loop.first() == SEQ_STEPS && dial.shown().bar == 2, "a button adds one, and shows it");
	check(bars(0) == 1 && bars(2) == 1 && w.lane(0).getLoop().first() == 0 && &w.lane(1) == &lane, "on its track alone");
	dragMouse(lane, lane.strokeAt(SEQ_STEPS + 2), lane.strokeAt(SEQ_STEPS + 2));
	check(data.steps(1)[SEQ_STEPS + 2].gate.load() && !data.steps(1)[2].gate.load(), "its steps are written there");
	w.click(dial, dial.placeOf(0.25));
	check(loop.first() == 0, "a click on the first half of the ring shows the first");
	w.click(dial, dial.placeOf(0.75));
	check(loop.first() == SEQ_STEPS, "and on the other half the second");
	check(press(*w.editor, "m2_bar_less") && question(*w.editor) == nullptr && bars(1) == 1 && loop.first() == 0, "a written bar is hidden immediately");
	check(press(*w.editor, "m2_bar_more") && data.steps(1)[SEQ_STEPS + 2].gate.load(), "it comes back with its steps");
	check(w.processor->edits().move(false) && bars(1) == 1 && w.processor->edits().move(false) && bars(1) == 2, "undo goes back over both");

	w.processor->releaseResources(); // the audio is the test's alone
	const auto playhead = [&](int step)
	{
		data.isPlaying.store(true);
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			const auto pattern = data.shown(t);
			data.heard[static_cast<std::size_t>(t)].store(pattern.index());
			data.places[static_cast<std::size_t>(t)].store(step % data.trackGrid(pattern).count());
		}
		frames(*w.editor, 1);
		return loop.first();
	};
	check(playhead(3) == 0 && playhead(SEQ_STEPS) == SEQ_STEPS && playhead(0) == 0, "the steps follow the playhead");
	playhead(SEQ_STEPS + 7);
	check(dial.shown().at == 0.75 && w.lane(0).getLoop().getDial().shown().at == 0.5, "every dial turns at its own pace");
	playhead(0);
	auto *follow = button(*w.editor, "Follow");
	check(follow != nullptr && follow->getToggleState(), "a button says that they do, in words");
	if (follow != nullptr)
		follow->setToggleState(false, juce::sendNotificationSync);
	check(!w.processor->viewState().pagesFollow.load(), "they can be asked not to");
	check(playhead(SEQ_STEPS + 1) == 0, "then they stay");
	data.selectScene(3);
	frames(*w.editor);
	check(&w.lane(1) == &lane && bars(1) == 1 && dial.shown().bars == 1, "another scene has its own bars");
	check(!press(lane, "Use Steps"), "and is written as the one before it");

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
	check(step.gate.load() && answer(*w.editor) && !step.gate.load(), "a double click removes it, after a yes");
	check(w.processor->edits().move(false) && step.gate.load(), "undo brings it back");

	// A drum: its strokes by name, each where the hand lands.
	auto &state = w.processor->getAPVTS();
	set(state, "m3_geom", static_cast<float>(GEOM_MEMBRANE));
	set(state, "m3_exciter", static_cast<float>(ExciterStrike));
	frames(*w.editor);
	const InstrumentBuilder builder;
	builder.choose(KnobWriter(state, "m3_"), drums::PARAMETER, DrumDjembe);
	frames(*w.editor);
	auto &drum = w.lane(2);
	auto &stroke = data.steps(2)[0];
	const auto low = [&](float height) { const auto f = drum.field(0); return juce::Point<float>(f.getCentreX(), f.getBottom() - height * f.getHeight()); };
	stroke.note.store(36 + 4); // a slap, at 0.9 of the way to the rim
	stroke.gate.store(true);
	frames(*w.editor);
	check(std::abs(drum.strokeAt(0).y - low(0.9f).y) < 1.0f, "a stroke is drawn where the hand lands");
	w.click(drum, low(0.2f));
	check(std::abs(drum.strokeAt(0).y - low(0.2f).y) < 1.0f && stroke.strikeZone.load() < 0.0f, "it can be brought anywhere on the head");
	auto again = std::make_unique<SequencerData>();
	again->fromXml(*data.toXml());
	check(std::abs(again->steps(2)[0].strikeZone.load() - stroke.strikeZone.load()) < 1e-4f, "and the session keeps it there");
	builder.choose(KnobWriter(state, "m3_"), drums::PARAMETER, DrumBayan);
	data.steps(2)[1].note.store(38); // no stroke on that key
	frames(*w.editor);
	const auto second = drum.field(1).getCentre();
	w.click(drum, second);
	check(data.steps(2)[1].note.load() == 36, "a silent key gives way to the first that plays");

	// One track in detail, whatever the view above shows.
	auto &seen = w.processor->viewState();
	showView(*w.processor, *w.editor, MainView::Overview, 2);
	w.lane(2);
	check(press(*w.editor, "One track") && seen.oneTrack.load(), "a button shows one track alone");
	frames(*w.editor);
	const auto shown = [&](int module) { return named<TrackLane>(*w.editor, "m" + juce::String(module + 1) + "_track") != nullptr; };
	check(!w.lined(0) && !w.lined(1) && shown(2) && !w.lined(3) && drum.getCurves() != nullptr, "it is the one that is worked on, with its curves");
	const auto lined = [&](int s) { return drum.getLocalArea(drum.getCurves(), drum.getCurves()->barBounds(0, s).toNearestInt()).toFloat().getCentreX() - drum.field(s).getCentreX(); };
	check(std::abs(lined(0)) < 1.5f && std::abs(lined(15)) < 1.5f, "each curve stands under its steps");
	seen.module.store(1);
	frames(*w.editor);
	check(shown(1) && !shown(2) && drum.getCurves() == nullptr, "another module chosen in Overview takes its track with it");
	check(press(*w.editor, "One track") && !seen.oneTrack.load(), "the same button shows them all");
	frames(*w.editor);
	check(w.lined(0) && shown(1) && w.lined(3) && lane.getCurves() == nullptr, "and they are simple again");
	showView(*w.processor, *w.editor, MainView::Overview);
	frames(*w.editor);
	check(shown(0) && w.lined(1) && w.lined(3) && lane.getCurves() == nullptr, "every track, each on its line but one");

	w.lane(1);
	check(press(*w.editor, "m2_phrase") && named<RollPicker>(*w.editor, "Rolls") != nullptr, "a track that plays its steps asks which roll it takes");
	check(press(*w.editor, "Use Piano roll") && named<RollPicker>(*w.editor, "Rolls") == nullptr && data.phrases.enabled({data.editedScene.load(), 1}), "it opens");
	check(press(*w.editor, "Roll") && named<RollPicker>(*w.editor, "Rolls") != nullptr, "the ways to write are there to choose");
	check(press(*w.editor, "Use Piano roll") && named<RollPicker>(*w.editor, "Rolls") == nullptr && data.phrases.enabled({data.editedScene.load(), 1}), "one is taken, the phrase is back");

	const auto openRoll = [&]() -> PhraseRoll * { auto *editor = named<PhraseEditor>(*w.editor, "Phrase editor"); return editor != nullptr ? findVisible<PhraseRoll>(*editor, [](const auto &) { return true; }) : nullptr; };
	{
		// A new voice can cross previous notes without taking over Tune.
		const int here = data.editedScene.load();
		const auto before = data.phrases.edit({here, 1});
		press(*w.editor, "Roll");
		check(!named<juce::Button>(*w.editor, "Use Strings roll")->isEnabled(), "strings need a tanpura, and the card says so");
		press(*w.editor, "Use Drone roll");
		frames(*w.editor);
		const auto line = [&] { return data.phrases.edit({here, 1}); };
		check(line().drone && line().enabled && line().notes == before.notes, "a phrase becomes a drone with its own notes");
		auto &roll = *openRoll();
		const auto &seen = roll.getFrame();
		const auto from = juce::Point<float>(seen.x(0.5), seen.area.getCentreY()), to = from.translated(0.3f * seen.area.getWidth(), -40.0f);
		auto *draw = named<juce::Button>(roll, "Draw");
		if (!draw || !clickWindow(*draw, draw->getLocalBounds().toFloat().getCentre(), 1))
			return missing(__LINE__);
		dragMouse(roll, from, to);
		frames(*w.editor);
		const auto drawn = line();
		const double middle = 0.5 * (seen.time(from.x) + seen.time(to.x));
		check(drawn.curve(instrument::LfoPitch).empty() && drawn.notes.size() == before.notes.size() + 1 &&
			std::any_of(drawn.notes.begin(), drawn.notes.end(), [middle](const auto &n)
			{ return n.start <= middle && n.end() >= middle && n.contour.size() >= 2 && n.contour.back().value > n.contour.front().value; }),
			"a drag over the keys draws its own rising pitch");
		w.processor->edits().move(false);
		check(line().notes == before.notes && line().curve(instrument::LfoPitch).empty(), "undone at once");
		w.processor->edits().move(true);
		press(*w.editor, "Roll");
		press(*w.editor, "Use Steps");
		frames(*w.editor);
		check(!data.phrases.enabled({here, 1}) && line().curve(instrument::LfoPitch).empty() && !named<PhraseEditor>(*w.editor, "Phrase editor"), "its steps are in the lane, unbent");
		enterRoll(*w.editor, 1, "Drone roll");
		check(line().drone && line().notes == drawn.notes && line().curve(instrument::LfoPitch).empty(), "and the line is found again");
		auto &view = w.processor->viewState();
		const auto height = named<SequencerDock>(*w.editor, "Sequencer dock")->getHeight();
		const int saved = view.stepsHeight.exchange(height);
		auto *close = named<juce::Button>(*w.editor, "Close");
		check(close && clickWindow(*close, close->getLocalBounds().toFloat().getCentre(), 1), "click Close after drawing a drone");
		frames(*w.editor);
		if (!openRoll() && w.lined(0) && shown(1) && w.lined(2) && w.lined(3))
			check(press(*w.editor, "m2_phrase") && openRoll() && line().notes == drawn.notes && line().curve(instrument::LfoPitch).empty(), "the same height also allows the drone to reopen with its curve");
		else
			return missing(__LINE__);
		view.stepsHeight.store(saved);
		press(*w.editor, "Roll");
		press(*w.editor, "Use Steps");
	}

	{
		// In Focus, the roll is that of the module that is shown.
		const int here = data.editedScene.load();
		const auto rolls = [&] { auto *open = named<PhraseEditor>(*w.editor, "Phrase editor"); return open != nullptr ? open->openedTrack() : -1; };
		const auto focus = [&](int module)
		{
			w.processor->viewState().chooseTrack(module);
			frames(*w.editor);
		};
		for (const int track : {0, 1, 3})
		{
			auto phrase = data.phrases.edit({here, track});
			phrase.enabled = track != 3;
			data.phrases.set({here, track}, std::move(phrase));
		}
		showView(*w.processor, *w.editor, MainView::Focus, 0);
		press(*w.editor, "m1_phrase");
		check(rolls() == 0, "in Focus, the roll of a track opens");
		w.processor->viewState().oneTrack.store(true);
		focus(1);
		check(rolls() == 1, "another track, its own roll");
		focus(3);
		check(rolls() == -1 && shown(3) && !shown(0) && !shown(1), "a track that plays its steps shows them, with no roll over them");
		focus(0);
		check(rolls() == 0, "the roll comes back with the next that has one");
		named<PhraseEditor>(*w.editor, "Phrase editor")->close();
		focus(1);
		check(rolls() == -1 && shown(1), "closed by hand, it stays closed");
		showView(*w.processor, *w.editor, MainView::Overview);
		press(*w.editor, "m1_phrase");
		showView(*w.processor, *w.editor, MainView::Focus, 1);
		frames(*w.editor);
		check(rolls() == 0, "opened under Overview, it stays as it is under Focus");
		named<PhraseEditor>(*w.editor, "Phrase editor")->close();
		showView(*w.processor, *w.editor, MainView::Overview);
		frames(*w.editor);
		for (const int track : {0, 1})
		{
			auto phrase = data.phrases.edit({here, track});
			phrase.enabled = false;
			data.phrases.set({here, track}, std::move(phrase));
		}
	}

	// A tanpura plays by itself: its lane shows its strings, and starts it even at rest.
	data.isPlaying.store(false);
	for (auto &one : data.heard)
		one.store(-1);
	set(state, "m4_geom", static_cast<float>(GEOM_STRING));
	set(state, "m4_exciter", static_cast<float>(ExciterPluck));
	set(state, "m4_string_set", static_cast<float>(Tanpura));
	frames(*w.editor);
	auto &fourth = data.tracks[3];
	const auto ribbons = [&] { return named<LaneDrone>(*w.editor, "m4_drone"); };
	check(named<juce::Button>(w.lane(3), "m4_tanpura_auto") != nullptr, "a tanpura has a button to play by itself");
	check(ribbons() == nullptr && named<juce::Button>(w.lane(0), "m1_tanpura_auto") == nullptr, "the others have none");
	w.lane(3);
	set(state, "m4_tanpura_auto", 1.0f);
	frames(*w.editor);
	const auto *still = named<LaneLoop>(*w.editor, "m4_loop");
	check(ribbons() != nullptr && still != nullptr && named<IconButton>(*w.editor, "m4_bar_more") == nullptr, "its strings are there instead of its steps, and its ornament without a loop");
	check(press(*w.editor, "m4_phrase"), "its roll opens like any other");
	frames(*w.editor);
	auto *strings = named<StringsRoll>(*w.editor, "Strings roll");
	check(strings != nullptr && openRoll() == nullptr, "it is that of its strings");
	if (strings != nullptr)
	{
		const auto value = [&](const char *id) { return state.getRawParameterValue(id)->load(); };
		const float first = value("m4_tanpura_gap1"), second = value("m4_tanpura_gap2"), force = value("m4_tanpura_touch2"), end = strings->endX();
		dragMouse(*strings, strings->dropAt(1), strings->dropAt(1).translated(40.0f, 30.0f));
		frames(*w.editor);
		check(value("m4_tanpura_gap1") > first && std::abs(value("m4_tanpura_gap1") + value("m4_tanpura_gap2") - first - second) < 1e-3f && value("m4_tanpura_touch2") < force && std::abs(strings->endX() - end) < 1.0f, "a pluck is pulled later and softer, the others stay");
		w.processor->edits().move(false);
		frames(*w.editor);
		check(std::abs(value("m4_tanpura_gap1") - first) < 1e-4f && std::abs(value("m4_tanpura_touch2") - force) < 1e-4f, "one undo puts it back");
		dragMouse(*strings, {strings->endX(), 40.0f}, {strings->endX() - 100.0f, 40.0f});
		frames(*w.editor);
		check(value("m4_tanpura_gap1") < first && std::abs(value("m4_tanpura_gap1") / value("m4_tanpura_gap2") - first / second) < 0.01f, "the end pulled in plays the whole cycle faster");
		w.processor->edits().move(false);
	}
	press(*w.editor, "Roll");
	press(*w.editor, "Use Piano roll");
	frames(*w.editor);
	check(state.getRawParameterValue("m4_tanpura_auto")->load() < 0.5f && data.phrases.enabled({data.editedScene.load(), 3}) && openRoll() != nullptr, "a tanpura takes a piano roll");
	press(*w.editor, "Roll");
	press(*w.editor, "Use Strings roll");
	frames(*w.editor);
	check(state.getRawParameterValue("m4_tanpura_auto")->load() > 0.5f && named<StringsRoll>(*w.editor, "Strings roll") != nullptr, "and its strings again");
	named<PhraseEditor>(*w.editor, "Phrase editor")->close();
	frames(*w.editor);
	const auto place = w.lane(3).field(2).getCentre();
	w.click(w.lane(3), place);
	check(!data.steps(3)[2].gate.load(), "which are out of reach");
	check(press(*w.editor, "m4_launch") && fourth.alone.load() && fourth.requested.load(), "its play button starts it at rest");
	check(press(*w.editor, "m4_launch") && !fourth.alone.load() && fourth.requested.load(), "and stops it, ready for the transport");
	frames(*w.editor);
	check(named<IconButton>(*w.editor, "m4_launch")->isLit(), "the strings stay lit at rest like the other tracks ready for transport");
	auto *other = named<TrackLine>(*w.editor, "m2_line");
	clickWindow(*other, {other->getWidth() - 5.0f, 5.0f}, 1);
	frames(*w.editor);
	check(w.processor->viewState().module.load() == 1, "a line that is clicked is the module every view shows");

	// Asked while the song goes, a track waits for its bar and blinks with the beats.
	{
		auto &asked = data.tracks[1];
		asked.running.store(true);
		asked.requested.store(false);
		data.hostPlaying.store(true);
		frames(*w.editor);
		auto *stopping = named<IconButton>(*w.editor, "m2_launch");
		const auto beatAt = [&](int place)
		{
			data.songPlace.store(place);
			frames(*w.editor, 1);
			return stopping->isLit();
		};
		bool dark = false;
		const bool onBeat = beatAt(3) && beatAt(4);
		for (int i = 0; i < 90 && !dark; ++i)
			dark = !beatAt(4);
		check(onBeat && dark && beatAt(5) && stopping->getShownIcon() == ui::IconId::stop, "a track that waits to stop shows it, lit on each beat");
		asked.running.store(false);
		frames(*w.editor);
		check(!stopping->isLit() && stopping->getShownIcon() == ui::IconId::play, "once stopped it blinks no more");
		asked.requested.store(true);
		data.songPlace.store(6);
		frames(*w.editor, 1);
		check(stopping->isLit() && stopping->getShownIcon() == ui::IconId::play, "and one that waits to play shows that");
		asked.running.store(true);
		data.hostPlaying.store(false);
		data.songPlace.store(-1);
	}
	set(state, "m4_tanpura_auto", 0.0f);
	w.lane(3);
	frames(*w.editor);
	check(ribbons() == nullptr && named<LaneLoop>(*w.editor, "m4_loop") != nullptr, "the steps are back");

	w.lane(1);
	auto phrase = data.phrases.edit({3, 1});
	phrase.enabled = true;
	phrase.automates = false;
	phrase.notes = {{0.0, 4.0, 60, 0.8f}};
	phrase.length = phrase.loopEnd = 16.0;
	data.phrases.set({3, 1}, phrase);
	frames(*w.editor);
	auto *written = named<LanePhrase>(*w.editor, "m2_lane_phrase");
	check(written != nullptr && named<PhraseEditor>(*w.editor, "Phrase editor") == nullptr, "a phrase is in its lane");
	if (written == nullptr)
		return 1;
	const auto notes = [&] { return data.phrases.edit({3, 1}).notes; };
	auto &roll = written->board();
	const auto frame = roll.getFrame();
	const juce::Point<float> free{frame.x(8.1), frame.row(63).getCentreY()};
	dragMouse(roll, free, free, 0, 2);
	check(notes().size() == 2 && notes()[1].note == 63 && notes()[1].start == 8.0, "a double click writes a note there");
	const auto clickBar = [&](const char *name)
	{
		auto *button = named<IconButton>(*w.editor, name);
		if (!button || !clickWindow(*button, button->getLocalBounds().toFloat().getCentre(), 1))
			return false;
		frames(*w.editor);
		return question(*w.editor) == nullptr;
	};
	const auto originalNotes = notes();
	check(clickBar("m2_zoom_in") && clickBar("m2_zoom_in"), "zoom into the roll");
	written->look(0.0);
	frames(*w.editor);
	check(clickBar("m2_page_next") && written->getSheet().view().start == 4.0 && clickBar("m2_page_previous") && written->getSheet().view().start == 0.0 && notes() == originalNotes,
		  "the arrows move a zoomed roll by one bar without editing it");
	check(clickBar("m2_fit_phrase"), "fit the roll again");
	check(clickBar("m2_bar_less") && clickBar("m2_bar_less") && notes().size() == 1,
		  "two clicks shorten the roll and hide the note at the edge");
	check(clickBar("m2_bar_more") && clickBar("m2_bar_more") && notes() == originalNotes,
		  "two clicks bring back exactly the same notes");
	const auto last = roll.getFrame().bounds(notes()[1]).getCentre();
	dragMouse(roll, last, last, 0, 2);
	auto *asked = question(*w.editor);
	auto *silent = asked != nullptr ? findVisible<juce::ToggleButton>(*asked, [](const auto &) { return true; }) : nullptr;
	if (silent == nullptr)
		return 1;
	silent->setToggleState(true, juce::sendNotificationSync);
	check(answer(*w.editor) && notes().size() == 1 && !w.processor->preferences().asksForDetails(), "and removes one, and it may ask no more for a note");
	roll.mouseWheelMove(mouse(roll, free, free, juce::ModifierKeys(juce::ModifierKeys::ctrlModifier), 0, false), {0.0f, 1.0f, false, false, false});
	const auto &view = written->getSheet().view();
	check(view.end - view.start < 16.0 && press(*written, "m2_fit_phrase") && view.end - view.start >= 16.0, "it zooms, and one button shows it all again");
	const auto span = [&] { return view.end - view.start; };
	const double rows = roll.getFrame().rows();
	check(press(*written, "m2_zoom_in") && span() < 16.0 && roll.getFrame().rows() < rows, "a button zooms, across and up");
	const double from = view.start, lowest = roll.getFrame().low;
	roll.mouseWheelMove(mouse(roll, free, free, juce::ModifierKeys(), 0, false), {0.0f, 0.25f, false, false, false});
	check(roll.getFrame().low > lowest && view.start == from, "the wheel goes up the notes");
	roll.mouseWheelMove(mouse(roll, free, free, juce::ModifierKeys(juce::ModifierKeys::shiftModifier), 0, false), {0.0f, -0.25f, false, false, false});
	check(view.start > from, "with Shift, along time");
	check(press(*written, "m2_zoom_out") && press(*written, "m2_fit_phrase") && span() >= 16.0, "and all of it again");
	// The phrase in its lane, then in the roll: they stay where they are left unless asked to follow.
	const auto follows = [&](const PhraseSheet &sheet, bool asked)
	{
		w.processor->viewState().pagesFollow.store(asked);
		data.heard[1].store(instrument::PatternId{3, 1}.index());
		data.phrasePositions[1].store(13.0);
		frames(*w.editor, 2);
		const bool there = sheet.view().start <= 13.0 && sheet.view().end >= 13.0;
		data.heard[1].store(-1);
		return there;
	};
	for (int i = 0; i < 8 && written->getSheet().view().end >= 13.0; ++i)
		press(*written, "m2_zoom_in");
	check(!follows(written->getSheet(), false) && follows(written->getSheet(), true), "a phrase follows the playhead when it is asked to");
	press(*written, "m2_fit_phrase");
	const auto *keys = named<PhraseKeys>(*written, "Phrase keys");
	check(keys != nullptr && std::abs(keys->rowOf(60).getCentreY() + keys->getY() - roll.getY() - roll.getFrame().row(60).getCentreY()) < 0.5f, "a piano names the notes, key by row");
	check(press(*w.editor, "m2_bar_more") && data.phrases.edit({3, 1}).length == 20.0 && press(*w.editor, "m2_bar_less") && data.phrases.edit({3, 1}).length == 16.0, "a phrase has its bars too");
	const auto sizeLane = [&](int height) { written->setSize(written->getWidth(), height); };
	const auto selector = [&] { return named<MenuPill>(*written, "m2_curve_selector"); };
	const auto shapes = [&] { return named<CurveShapes>(*written, "Curve shapes"); };
	sizeLane(86);
	check(named<MenuPill>(*written, "m2_written_here") && !selector() && !shapes(), "a shallow roll keeps only the original compact menu");
	sizeLane(350);
	check(w.lined(0) && w.lined(2) && w.lined(3) && selector() && !shapes() && selector()->getChoice() == "No curve"
		&& selector()->getY() > roll.getBottom() && roll.getX() - selector()->getRight() == 6, "the selector starts beside the empty automation grid");
	const auto initialRoll = roll.getBounds();
	const auto initialMenu = selector() ? selector()->getBounds() : juce::Rectangle<int>();
	written->selectCurve(instrument::LfoHardness);
	auto &curve = written->board();
	check(selector() && selector()->getY() == curve.getY() && selector()->getBounds() == initialMenu && roll.getBounds() == initialRoll && roll.isVisible() && curve.isVisible() && roll.getBottom() <= curve.getY()
		&& roll.getX() == curve.getX() && roll.getWidth() == curve.getWidth(), "one curve below the notes shares their timeline");
	const auto besideCurve = [&]
	{
		return shapes() && selector() && shapes()->getRight() == selector()->getRight() && shapes()->getY() >= selector()->getBottom()
			&& shapes()->getBottom() <= curve.getBottom() && shapes()->getRight() < curve.getX();
	};
	check(besideCurve(), "Shapes sits below the selected parameter without covering the curve");
	auto *grip = named<DockGrip>(*written, "m2_automation_divider");
	if (grip && selector())
	{
		const int initial = curve.getHeight();
		check(grip->getX() < selector()->getX() && grip->getRight() >= curve.getRight(), "the grip spans controls and curve");
		pullMouse(*grip, {0.0f, -30.0f});
		check(curve.getHeight() == initial + 30 && selector()->getY() == curve.getY(), "pulling up enlarges the curve and moves its selector");
		pullMouse(*grip, {0.0f, 500.0f});
		check(curve.getHeight() >= 56 && curve.getHeight() < initial && besideCurve(), "the curve stays usable at the bottom");
		pullMouse(*grip, {0.0f, -500.0f});
		check(roll.getHeight() >= 116 && selector()->getY() == curve.getY(), "pulling to the top leaves room for the notes");
		grip->onDoubleClick();
		check(curve.getHeight() == initial, "double-click restores the default height");
	}
	else
		check(false, "the separator is available");
	dragMouse(curve, {20.0f, 40.0f}, {200.0f, 10.0f});
	const auto firstCurve = data.phrases.edit({3, 1}).curve(instrument::LfoHardness);
	written->selectCurve(instrument::LfoPan);
	dragMouse(curve, {20.0f, 10.0f}, {200.0f, 40.0f});
	const auto both = data.phrases.edit({3, 1});
	written->selectCurve(instrument::NOTE_LANE);
	check(roll.isVisible() && !curve.isVisible() && !shapes() && selector() && selector()->getChoice() == "No curve" && selector()->getBounds() == initialMenu && roll.getBounds() == initialRoll && grip && grip->isVisible(), "no curve leaves the selector, grip and notes in place");
	written->selectCurve(instrument::LfoHardness);
	check(written->getTarget() == instrument::LfoHardness && !firstCurve.empty() && both.curve(instrument::LfoHardness) == firstCurve
		&& !both.curve(instrument::LfoPan).empty() && data.phrases.edit({3, 1}) == both, "selecting either curve never edits the other");
	showView(*w.processor, *w.editor, MainView::Focus, 1);
	sizeLane(350);
	check(selector() && !shapes() && roll.isVisible() && curve.isVisible() && selector()->getY() == curve.getY(), "Focus has the same automation header");
	frames(*w.editor);
	sizeLane(350);
	check(selector() && !shapes() && roll.isVisible() && curve.isVisible(), "Focus with every track also shows the selector");
	showView(*w.processor, *w.editor, MainView::Overview, 1);
	sizeLane(350);
	check(besideCurve() && roll.isVisible() && curve.isVisible(), "back in the shared sequencer the selection returns");
	written->write(instrument::LfoHardness);
	check(!selector() && !shapes() && !roll.isVisible() && curve.isVisible(), "the original menu can still show a curve alone");
	check(!data.phrases.edit({3, 1}).curve(instrument::LfoHardness).empty() && notes().size() == 1, "a curve is drawn there too");
	check(press(*written, "m2_open_roll") && named<PhraseEditor>(*w.editor, "Phrase editor") != nullptr && named<PhraseCurve>(*w.editor, "Phrase curve " + juce::String(static_cast<int>(instrument::LfoHardness))) != nullptr,
		  "its corner opens the roll, with that curve");

	// Steps are selected, copied and pasted: in another bar, on another track, in another scene.
	press(*w.editor, "Close");
	data.selectScene(6);
	frames(*w.editor);
	auto &dock = *named<SequencerDock>(*w.editor, "Sequencer dock");
	auto &one = w.lane(0);
	check(press(one, "Use Steps"), "a track that nobody wrote on asks first");
	frames(*w.editor);
	const auto key = [&](int code, int modifiers = juce::ModifierKeys::commandModifier) { return dock.keyPressed(juce::KeyPress(code, modifiers, 0)); };
	const auto lit = [&](int track, std::vector<int> wanted)
	{
		std::vector<int> found;
		for (int s = 0; s < data.trackGrid(track).count(); ++s)
			if (data.steps(track)[static_cast<size_t>(s)].gate.load())
				found.push_back(s);
		return found == wanted;
	};
	for (const int s : {1, 3})
		w.click(one, one.strokeAt(s));
	dragMouse(one, one.strokeAt(0), one.strokeAt(3), juce::ModifierKeys::shiftModifier);
	check(lit(0, {1, 3}) && key('C') && lit(0, {1, 3}), "with Shift, a drag selects and writes nothing");
	press(*w.editor, "m1_bar_more");
	frames(*w.editor);
	check(press(*w.editor, "Paste") && lit(0, {1, 3, SEQ_STEPS + 1, SEQ_STEPS + 3}), "what was copied is pasted in the bar in sight");
	auto &two = w.lane(1);
	press(*w.editor, "m2_phrase"); // it came here in its roll
	press(*w.editor, "Roll");
	press(*w.editor, "Use Steps");
	frames(*w.editor);
	check(two.isChosen() && !one.isChosen() && named<ClipTools>(*w.editor, "Clipboard")->getTrack() == 1, "the chosen track shows itself, and the buttons tell its name");
	w.processor->viewState().module.store(2);
	frames(*w.editor);
	check(w.lane(2).isChosen(), "the module that Focus turns to is chosen too");
	check(&w.lane(1) == &two && key('V') && lit(1, {1, 3}) && lit(0, {1, 3, SEQ_STEPS + 1, SEQ_STEPS + 3}), "or on the track that is open now");
	check(key('D') && lit(1, {1, 3, SEQ_STEPS + 1, SEQ_STEPS + 3}) && two.getLoop().first() == SEQ_STEPS, "a bar is duplicated after itself, and shown");
	check(w.processor->edits().move(false) && lit(1, {1, 3}), "one undo takes it back");
	frames(*w.editor);
	check(key('X') && lit(1, {}) && w.processor->edits().move(false) && lit(1, {1, 3}), "a bar is cut at once, since it can be pasted");
	auto *framing = named<IconButton>(*w.editor, "Select notes");
	framing->setToggleState(true, juce::sendNotificationSync);
	dragMouse(two, two.strokeAt(2), two.strokeAt(8));
	framing->setToggleState(false, juce::sendNotificationSync);
	w.processor->preferences().askForDetails(true);
	check(lit(1, {1, 3}) && key(juce::KeyPress::deleteKey, 0) && lit(1, {1, 3}) && answer(*w.editor) && lit(1, {1}), "a button selects without Shift, and Delete asks");
	two.actOn(ClipAct::Copy, true);
	w.lane(3).actOn(ClipAct::Paste, false);
	check(lit(3, {1}) && lit(1, {1}) && &w.lane(1) == &two, "the menu of a dial copies a whole sequence to another track");
	two.actOn(ClipAct::Duplicate, false);
	check(lit(1, {1, SEQ_STEPS + 1}) && two.getLoop().first() == SEQ_STEPS, "and duplicates the bar in sight");
	press(*w.editor, "m2_bar_more");
	frames(*w.editor);
	data.selectScene(7);
	frames(*w.editor);
	check(key(juce::KeyPress::escapeKey, 0) && press(*w.editor, "Paste") && lit(1, {1}), "another scene takes them too");
	// The same buttons work on a roll: the bars in sight when nothing is chosen, with their curves.
	enterRoll(*w.editor, 1);
	auto &sheet = *named<PhraseRoll>(*w.editor, "Phrase notes");
	const auto whole = [&] { return data.phrases.edit({7, 1}); };
	const auto first = whole();
	check(press(*w.editor, "Duplicate") && whole().length == 2.0 * first.length && whole().notes.size() == 2 * first.notes.size(), "a roll is duplicated by the bars in sight");
	press(*w.editor, "Copy");
	frames(*w.editor); // there is something to paste now
	check(sheet.isVisible() && press(*w.editor, "Cut") && whole().notes.size() == first.notes.size() && press(*w.editor, "Paste") && whole().notes.size() == 2 * first.notes.size(), "cut and pasted back");
	return passed ? 0 : 1;
}
