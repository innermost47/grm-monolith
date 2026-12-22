// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "models/ModuleGeom.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/BodyView.h"
#include "widgets/KeyboardDock.h"
#include "widgets/HaloView.h"
#include "widgets/RoomPlan.h"
#include "models/SongPlace.hpp"
#include "widgets/ModuleCard.h"
#include "widgets/TransportBar.h"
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
	auto *keys = named<KeyboardDock>(editor, "Keyboard dock");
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

	// The room: a module pulled aside takes its sound with it.
	showView(*processor, editor, MainView::Room);
	auto *plan = named<RoomPlan>(editor, "Room plan");
	if (!plan)
		return 1;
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
	check(look.skins[1].load() == 1 + SkinEmbers && named<HaloView>(editor, "m2_halo"), "a module takes a skin of its own, seen on its halo");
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
