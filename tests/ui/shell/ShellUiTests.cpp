// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/bodies/ModuleGeom.hpp"
#include "support/stage/EditorHarness.hpp"
#include "widgets/bodies/BodyView.h"
#include "widgets/shell/DockGrip.h"
#include "widgets/keys/KeyboardDock.h"
#include "widgets/modules/ModuleDisc.h"
#include "widgets/rolls/phrase/PhraseKeys.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/room/RoomPlan.h"
#include "widgets/sequencer/SequencerDock.h"
#include "models/sequencer/SongPlace.hpp"
#include "widgets/modules/ModuleCard.h"
#include "widgets/knobs/ParamIcon.h"
#include "widgets/sequencer/TransportBar.h"
#include <cstdio>

// The window itself: its views and what is docked, the look of the project, the body and the room pulled by the mouse, the
// keys of the screen.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_Standalone);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("shell-test"));
	auto &state = processor->getAPVTS();
	auto &view = processor->viewState();
	GrmMonolithPluginEditor editor(*processor);
	frames(editor);
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	const auto shows = [&](const char *name) { return named<juce::Component>(editor, name) != nullptr; };

	for (const char *name : {"Focus", "Gestures", "Room", "Overview"})
	{
		auto *rail = findVisible<NavRail>(editor, [](const auto &) { return true; });
		check(rail && press(*rail, name) && findVisible<juce::Component>(*rail->getParentComponent(), [&](const auto &c) { return c.getName() == name && dynamic_cast<const juce::Button *>(&c) == nullptr; }), name);
	}
	// Between its items, the rail is made of what the other panels are made of.
	if (auto *rail = findVisible<NavRail>(editor, [](const auto &) { return true; }))
	{
		const auto drawn = rail->createComponentSnapshot(rail->getLocalBounds());
		juce::Image panel(juce::Image::ARGB, rail->getWidth(), rail->getHeight(), true);
		{
			juce::Graphics g(panel);
			ui::drawPanelFrame(g, rail->getLocalBounds().toFloat());
		}
		juce::RectangleList<int> bare(rail->getLocalBounds().withTrimmedTop(rail->getHeight() / 2));
		for (const auto *item : rail->getChildren())
			bare.subtract(item->getBounds());
		int seen = 0, other = 0;
		for (int y = 0; y < rail->getHeight(); y += 3)
			for (int x = 0; x < rail->getWidth(); x += 3)
				if (bare.containsPoint(x, y))
				{
					++seen;
					other += drawn.getPixelAt(x, y) == panel.getPixelAt(x, y) ? 0 : 1;
				}
		check(seen > 1000 && other == 0, "the rail is a panel like the others");
	}
	bool docks = shows("Sequencer dock") && !shows("Mixer dock") && !shows("Keyboard dock");
	docks &= press(editor, "Mixer") && press(editor, "Keyboard") && shows("Mixer dock") && shows("Keyboard dock");
	docks &= press(editor, "Sequencer") && !shows("Sequencer dock");
	check(docks && !view.sequencer.load() && view.mixer.load(), "what is docked below comes and goes");
	press(editor, "Mixer");

	// The body, pulled: its handle turns the knobs it names.
	auto *body = named<BodyView>(editor, "m1_body");
	check(body != nullptr, "a card draws its body");
	if (!body)
		return 1;
	preview(*body, "body.png"); // a drawing says where its handles are
	juce::File::getCurrentWorkingDirectory().getChildFile("body.png").deleteFile();
	const auto handle = body->handleOf("size");
	auto *size = state.getParameter("m1_size");
	set(state, "m1_size", size->convertFrom0to1(0.5f));
	const float before = size->getValue();
	if (handle)
		dragMouse(*body, *handle, handle->translated(-20.0f, 0.0f));
	check(handle && size->getValue() != before, "pulling the body changes its size");
	processor->edits().move(false);
	flushChanges();
	check(std::abs(size->getValue() - before) < 1e-4f, "in one undo");

	// A key of the screen is a key.
	auto *keys = named<PianoKeys>(editor, "Keys");
	if (!keys)
		return 1;
	juce::AudioBuffer<float> audio(juce::jmax(2, processor->getTotalNumOutputChannels()), 512);
	processor->setRateAndBufferSizeDetails(48000.0, 512);
	processor->prepareToPlay(48000.0, 512);
	juce::MidiBuffer none;
	processor->processBlock(audio, none);
	juce::Thread::sleep(1500); // the solver
	float loudest = 0.0f;
	const auto listen = [&](int blocks)
	{
		loudest = 0.0f;
		for (int i = 0; i < blocks; ++i)
		{
			juce::MidiBuffer midi;
			processor->processBlock(audio, midi);
			loudest = juce::jmax(loudest, audio.getMagnitude(0, 512));
		}
	};
	listen(20);
	const float silence = loudest;
	const auto key = keys->keyBounds(48).getCentre().translated(0.0f, 20.0f);
	keys->mouseDown(mouse(*keys, key, key, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1, false));
	listen(20);
	keys->mouseUp(mouse(*keys, key, key, {}, 1, false));
	check(silence < 1e-5f && loudest > 1e-4f, "a key of the screen is heard");

	// A tip is written as large as the rest: it grows with the window, and keeps its size in a small one.
	{
		juce::TooltipWindow *tip = nullptr;
		for (auto *layer : editor.getChildren())
			for (auto *child : layer->getChildren())
				if (auto *found = dynamic_cast<juce::TooltipWindow *>(child))
					tip = found;
		if (!tip)
			return 1;
		const auto usualSize = editor.getBounds();
		bool near = true;
		const auto heightAt = [&](float scale)
		{
			editor.setSize(juce::roundToInt(Desk::WIDTH * scale), juce::roundToInt(Desk::HEIGHT * scale));
			const juce::Point<int> pointer(editor.getWidth() / 3, editor.getHeight() / 3);
			tip->displayTip(editor.localPointToGlobal(pointer), "Open this module in Focus");
			const auto area = editor.getLocalArea(tip, tip->getLocalBounds());
			near &= editor.getLocalBounds().contains(area) && area.toFloat().getPosition().getDistanceFrom(pointer.toFloat()) < 40.0f * juce::jmax(1.0f, scale);
			if (argc > 2)
				preview(editor, juce::String(argv[2]) + "-" + juce::String(juce::roundToInt(100.0f * scale)) + ".png");
			tip->hideTip();
			return area.getHeight();
		};
		const int small = heightAt(0.6f), usual = heightAt(1.0f), large = heightAt(1.5f);
		std::printf("  a tip is %d px high in a small window, %d in the usual one, %d in a large one\n", small, usual, large);
		check(near && usual >= 24 && small == usual && std::abs(large - 1.5f * static_cast<float>(usual)) <= 2.0f, "a tip is easy to read whatever the size of the window");
		editor.setBounds(usualSize);
	}

	// The top bar: where the song is, its beats, what the sound costs.
	{
		auto &song = processor->getSequencerData();
		SongPlace place;
		place.bar = 6;
		place.beat = 2;
		song.songPlace.store(place.packed());
		frames(editor);
		const auto *shown = named<SongPlaceView>(editor, "Song place");
		check(shown && shown->text() == "007 . 3" && named<MetronomeView>(editor, "Metronome dots") && named<LoadView>(editor, "Load"), "the bar and the beat are written, the load too");
		song.songPlace.store(-1);
		song.metronome.store(true);
		juce::MemoryBlock saved;
		processor->getStateInformation(saved);
		song.metronome.store(false);
		processor->setStateInformation(saved.getData(), static_cast<int>(saved.getSize()));
		check(song.metronome.load(), "a session remembers its metronome");
		song.metronome.store(false);
	}

	// What plays a module is chosen on its card.
	for (const char *suffix : {"keyboard", "sequencer", "keytrack"})
	{
		const juce::String id = juce::String("m1_") + suffix;
		auto *button = named<IconButton>(editor, id);
		auto *route = button != nullptr ? button->findParentComponentOfClass<ParamIcon>() : nullptr;
		const auto read = [&] { return state.getRawParameterValue(id)->load(); };
		const float before = read();
		if (route != nullptr)
		{
			button->setToggleState(!button->getToggleState(), juce::sendNotificationSync);
			flushChanges();
		}
		check(route != nullptr && read() == 1.0f - before && route->getParentComponent()->getLocalBounds().contains(route->getBounds()), "a card routes the keys, the steps and the notes");
		set(state, id, before);
	}
	set(state, "m1_power", 0.0f);
	frames(editor);
	check(named<IconButton>(editor, "m1_keyboard") == nullptr, "a module that is off has none");
	set(state, "m1_power", 1.0f);
	frames(editor);

	// Overview: with nothing docked, a card gives the room it has to the knobs that did not fit.
	{
		const auto count = [&](bool docked)
		{
			view.sequencer.store(docked);
			view.keyboard.store(false);
			view.mixer.store(false);
			showView(*processor, editor, MainView::Focus);
			showView(*processor, editor, MainView::Overview);
			int knobs = 0;
			bool inside = true;
			if (auto *card = named<ModuleCard>(editor, "m1_card"))
				for (auto *child : card->getChildren())
					if (child->isVisible() && (dynamic_cast<ParamKnob *>(child) != nullptr || dynamic_cast<ParamSwitch *>(child) != nullptr))
					{
						++knobs;
						inside &= card->getLocalBounds().contains(child->getBounds());
					}
			return inside ? knobs : -1;
		};
		const int squeezed = count(true), roomy = count(false);
		std::printf("  knobs of a card: %d squeezed, %d alone\n", squeezed, roomy);
		check(squeezed >= 3 && roomy > squeezed && control(editor, "m1_pickup") && control(editor, "m1_pan"), "a tall card shows every knob that is heard");
		view.sequencer.store(true);
	}

	// The edge of the sequencer shares the height with the view, for its lanes and for a phrase.
	{
		view.keyboard.store(false);
		view.mixer.store(false);
		view.sequencer.store(true);
		showView(*processor, editor, MainView::Focus);
		showView(*processor, editor, MainView::Overview);
		auto *edge = named<DockGrip>(editor, "Sequencer dock edge");
		auto *dock = named<SequencerDock>(editor, "Sequencer dock");
		auto *page = named<juce::Component>(editor, "Overview");
		if (!edge || !dock || !page)
			return 1;
		const auto pull = [&](float up)
		{
			pullMouse(*edge, {0.0f, -up});
			frames(editor);
		};
		const int usual = dock->getHeight(), whole = page->getHeight() + usual;
		const int row = page->getBottom();
		pull(120.0f);
		check(dock->getHeight() == usual + 120 && page->getHeight() + dock->getHeight() == whole && page->getBottom() == row - 120, "the edge of the sequencer is pulled up, the view gives its place");
		pull(2000.0f);
		check(page->isVisible() && page->getHeight() >= 200, "the lanes always leave a view that can be read");
		pull(-2000.0f);
		check(dock->getHeight() < usual && dock->getHeight() > 100, "and they keep a height that can be played");
		edge->mouseDoubleClick(mouse(*edge, {}, {}, {}, 2, false));
		check(dock->getHeight() == usual, "a double-click gives the usual height back");

		enterRoll(editor, 0);
		auto *roll = named<PhraseRoll>(editor, "Phrase notes");
		if (!roll)
			return 1;
		const int phrase = dock->getHeight();
		const float key = roll->boundsOf({0.0, 1.0, 60, 0.8f}).getHeight();
		const int notes = juce::roundToInt(static_cast<float>(roll->getHeight()) / key);
		pull(150.0f);
		const float taller = roll->boundsOf({0.0, 1.0, 60, 0.8f}).getHeight();
		check(dock->getHeight() == phrase + 150 && std::abs(taller - key) < 1.0f && juce::roundToInt(static_cast<float>(roll->getHeight()) / taller) > notes + 5, "a taller piano roll shows more notes, of the same height");
		pull(2000.0f);
		check(!page->isVisible() && dock->getHeight() == whole + 10 && view.phraseWhole.load(), "pulled to the top, a phrase has the place of the view");
		juce::MemoryBlock kept;
		processor->getStateInformation(kept);
		press(editor, "Focus");
		frames(editor);
		check(named<juce::Component>(editor, "Focus") && dock->getHeight() == phrase + 150, "asking for a view gives it its place back");
		press(editor, "Whole height");
		const bool all = dock->getHeight() == whole + 10;
		press(editor, "Whole height");
		check(all && dock->getHeight() == phrase + 150, "a button does it too, there and back");
		auto twin = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("shell-dock"));
		twin->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
		check(twin->viewState().phraseHeight.load() == phrase + 150 && twin->viewState().phraseWhole.load() && twin->viewState().stepsHeight.load() == 0, "a session keeps the heights");
		press(editor, "Close");
		press(editor, "Overview");
		view.chooseTrack(1); // it plays its steps
		press(editor, "One track");
		frames(editor);
		const int detail = dock->getHeight();
		press(editor, "One track");
		frames(editor);
		check(detail > usual && dock->getHeight() == usual, "the lanes have a height of their own");
	}

	// The room: a module pulled aside takes its sound with it.
	showView(*processor, editor, MainView::Room);
	auto *plan = named<RoomPlan>(editor, "Room plan");
	if (!plan)
		return 1;
	{
		// Closer: what is under the mouse stays there, and the modules come apart.
		set(state, "m2_pan", 0.6f);
		set(state, "m3_pan", -0.6f);
		frames(editor);
		const auto apart = [plan] { return plan->placeOf(0).getDistanceFrom(plan->placeOf(1)); };
		const float together = apart();
		const auto under = plan->placeOf(0);
		juce::MouseWheelDetails wheel{0.0f, 0.6f, false, false, false};
		plan->mouseWheelMove(mouse(*plan, under, under, {}, 0, false), wheel);
		check(apart() > 1.8f * together && plan->placeOf(0).getDistanceFrom(under) < 1.0f, "the wheel comes closer to what is under the mouse");
		const auto seen = plan->placeOf(1);
		const juce::Point<float> floor(60.0f, 60.0f);
		dragMouse(*plan, floor, floor.translated(20.0f, 30.0f));
		check(plan->placeOf(1).getDistanceFrom(seen.translated(20.0f, 30.0f)) < 1.0f, "the floor is dragged with what stands on it");
		juce::MemoryBlock kept;
		processor->getStateInformation(kept);
		auto twin = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("shell-room"));
		twin->setStateInformation(kept.getData(), static_cast<int>(kept.getSize()));
		check(std::abs(twin->viewState().room.zoom.load() - view.room.zoom.load()) < 1e-3f && std::abs(twin->viewState().room.y.load() - view.room.y.load()) < 1e-3f, "a session keeps what is seen of the room");
		press(editor, "The whole room");
		check(plan->showsWhole() && std::abs(apart() - together) < 0.5f, "the whole room comes back");
		press(editor, "Frame the modules");
		bool inside = apart() > 2.0f * together;
		for (int m = 0; m < NUM_MODULES; ++m)
			inside &= plan->getLocalBounds().toFloat().reduced(20.0f).contains(plan->placeOf(m));
		check(inside, "the modules are framed, all of them");
		const float usualPlace = state.getParameter("m2_distance")->getDefaultValue();
		set(state, "m2_distance", 4.0f);
		frames(editor);
		const auto second = plan->placeOf(1);
		plan->mouseDown(mouse(*plan, second, second, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1, false));
		plan->mouseDoubleClick(mouse(*plan, second, second, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 2, false));
		plan->mouseUp(mouse(*plan, second, second, {}, 2, false));
		check(std::abs(state.getParameter("m2_distance")->getValue() - usualPlace) < 1e-3f, "a double-click takes a module back to its usual place");
		plan->showWhole();
	}
	const auto at = plan->placeOf(0);
	const float pan = state.getRawParameterValue("m1_pan")->load(), away = state.getRawParameterValue("m1_distance")->load();
	dragMouse(*plan, at, at.translated(120.0f, -60.0f));
	check(state.getRawParameterValue("m1_pan")->load() > pan && state.getRawParameterValue("m1_distance")->load() > away, "a module moved to the right and away is heard there");

	// The look: of the window, of each module; it belongs to the session.
	auto &look = view.look;
	const auto plain = ui::moduleColour(1);
	check(press(editor, "Look") && named<juce::ComboBox>(editor, "look_window"), "the look has its view");
	auto *second = named<juce::ComboBox>(editor, "m2_look_skin");
	if (!second)
		return 1;
	second->setSelectedId(2 + SkinEmbers, juce::sendNotificationSync);
	frames(editor);
	check(look.skins[1].load() == 1 + SkinEmbers && named<ModuleDisc>(editor, "m2_disc"), "a module takes a skin of its own, seen on its halo");
	check(ui::moduleColour(1) != plain && Skins::id() == SkinLacquer && named<juce::ComboBox>(editor, "look_window"), "the window is drawn again, on the same view");
	if (argc > 1)
		preview(editor, juce::String(argv[1]));
	showView(*processor, editor, MainView::Room);
	juce::MemoryBlock session;
	processor->getStateInformation(session);
	auto other = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("shell-other"));
	{
		GrmMonolithPluginEditor plainWindow(*other);
		frames(plainWindow);
		check(ui::moduleColour(1) == plain, "another window keeps its own look");
		frames(editor);
		check(ui::moduleColour(1) != plain, "and this one its own");
	}
	other->setStateInformation(session.getData(), static_cast<int>(session.getSize()));
	check(other->viewState().look.read() == look.read() && other->viewState().shown() == MainView::Room, "a session finds its look and its view again");
	bool all = true;
	for (int skin = 0; skin < SkinCount; ++skin)
		for (int which = 0; which < static_cast<int>(MainView::Count); ++which)
		{
			look.skin.store(skin);
			view.view.store(which);
			frames(editor, 2);
			all &= Skins::id() == skin && editor.createComponentSnapshot(editor.getLocalBounds(), true, 0.25f).isValid();
		}
	check(all, "every view can be drawn in every skin");
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
