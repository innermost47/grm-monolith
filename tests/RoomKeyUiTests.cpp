// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/EditorHarness.hpp"
#include "widgets/ParamControl.h"
#include "widgets/RoomPage.h"
#include <cstdio>

// The room on the Stage and the levels in the mixer: what acts, what the keys hold, what a session keeps.
int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-room");
	const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	processor->viewState().mixer.store(true);
	processor->viewState().sequencer.store(false); // room for the whole panel
	GrmMonolithPluginEditor editor(*processor);
	editor.setTopLeftPosition(-20000, 0); // on the desktop, on no screen: its views follow the chosen module
	editor.setOpaque(true);
	editor.addToDesktop(0);
	editor.setVisible(true);
	auto *mixer = named<MixerDock>(editor, "Mixer dock");
	processor->viewState().mixer.store(false); // the mixer stays alive; the room takes its place
	showView(*processor, editor, instrument::MainView::Room);
	bool passed = true;
	const auto check = [&](bool ok, const char *what)
	{
		std::printf("  [%s] %s\n", ok ? "ok" : "FAIL", what);
		passed &= ok;
	};
	auto *room = named<RoomPage>(editor, "Room");
	auto *view = findVisible<RoomKeyView>(editor, [](const auto &) { return true; });
	if (!room || !mixer || !view)
		return 1;
	auto *mode = state.getParameter(instrument::ROOM_KEY_ID), *heard = state.getParameter(instrument::ROOM_ON_ID), *distance = state.getParameter("m1_distance");
	distance->setValueNotifyingHost(0.7f);
	const float original = distance->getValue();
	const auto acts = [](juce::Component &where, const juce::String &id)
	{
		auto *control = findVisible<ParamControl>(where, [&](const ParamControl &item) { return item.getParameterId() == id; });
		return control != nullptr && control->isEnabled();
	};
	check(mode->getValue() == 0.0f, "the keys do not move the modules by default");
	for (const bool active : {false, true, false})
	{
		mode->setValueNotifyingHost(active ? 1.0f : 0.0f);
		flushChanges();
		bool held = distance->getValue() == original && acts(*room, "m1_distance") == !active;
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			held &= acts(*mixer, "m" + juce::String(m + 1) + "_pan");
		check(held, active ? "the keys hold the distances" : "the distances are free");
		check(view->isEnabled() == active && acts(*room, instrument::ROOM_KEY_DEPTH_ID) == active && acts(*room, instrument::ROOM_KEY_PHASE_ID) == active && acts(*room, instrument::ROOM_KEY_ID),
			  "the settings of the keys follow their switch");
	}
	for (auto size : {juce::Point<int>(1200, 822), juce::Point<int>(1920, 1080)})
	{
		editor.setSize(size.x, size.y);
		bool tidy = true;
		std::vector<juce::Rectangle<int>> taken;
		for (auto *child : room->getChildren())
			if (auto *control = dynamic_cast<ParamControl *>(child); control && control->isVisible())
			{
				tidy &= !control->getBounds().isEmpty() && room->getLocalBounds().contains(control->getBounds());
				for (const auto &other : taken)
					tidy &= !other.intersects(control->getBounds());
				taken.push_back(control->getBounds());
			}
		check(tidy && taken.size() >= 11, "every control of the room has its place");
	}
	mode->setValueNotifyingHost(1.0f);
	heard->setValueNotifyingHost(0.0f);
	flushChanges();
	bool quiet = acts(*room, instrument::ROOM_ON_ID) && !view->isEnabled() && acts(*room, "m1_distance");
	for (const auto *id : {"coup_room", "coup_walls", "coup_floor", "coup_ceiling", "coup_furnish"})
		quiet &= !acts(*room, id);
	check(quiet, "without a room only its switch acts, and the distances still set the levels");
	heard->setValueNotifyingHost(1.0f);
	mode->setValueNotifyingHost(0.0f);
	flushChanges();

	bool outputs = processor->isHostDriven();
	for (int m = 0; outputs && m < instrument::NUM_MODULES; ++m)
	{
		auto *output = mixer->outputButton(m);
		auto *stem = state.getParameter("m" + juce::String(m + 1) + "_" + instrument::STEM_ROOM_ID);
		outputs &= output != nullptr && output->getButton().getButtonText() == "Dry";
		stem->setValueNotifyingHost(1.0f);
		outputs &= output != nullptr && output->getButton().getToggleState() && output->getButton().getButtonText() == "Room";
		stem->setValueNotifyingHost(0.0f);
	}
	check(outputs, "in a host each strip chooses what its own output carries");

	mode->setValueNotifyingHost(1.0f);
	flushChanges();
	processor->viewState().module.store(1);
	frames(editor);
	auto *curve = control<ParamMenu>(*room, "m2_room_key_curve");
	auto *phase = control<ParamValue>(*room, "m2_room_key_phase");
	if (!curve || !phase)
		return missing(__LINE__);
	const bool moved = phase->isEnabled();
	curve->choose(instrument::RoomKeyLowNear);
	flushChanges();
	check(moved && !phase->isEnabled() && state.getRawParameterValue("m2_room_key_curve")->load() == instrument::RoomKeyLowNear, "the chosen module shows its curve; a ramp has no phase");
	if (argc == 2)
		preview(editor, argv[1]);
	curve->choose(instrument::RoomKeyZone);
	// Everything docked: one subject at a time, and all of them can be reached.
	processor->viewState().keyboard.store(true);
	processor->viewState().sequencer.store(true);
	processor->viewState().mixer.store(true);
	editor.setSize(1200, 740);
	showView(*processor, editor, instrument::MainView::Overview);
	showView(*processor, editor, instrument::MainView::Room, 1);
	room = named<RoomPage>(editor, "Room");
	bool reached = room && control(*room, "coup_walls") && !control(*room, "m2_distance") && turnTo(*room, "Place") && control(*room, "m2_distance") && turnTo(*room, "Keys");
	for (const auto *id : {"m2_room_key_curve", "m2_room_key_phase", instrument::ROOM_KEY_DEPTH_ID, instrument::ROOM_KEY_PHASE_ID, instrument::ROOM_KEY_ID})
	{
		auto *part = room ? control(*room, id) : nullptr;
		reached &= part && part->getHeight() >= 30 && room->getLocalBounds().contains(part->getBounds());
	}
	check(reached, "a short room shows its subjects one by one");
	processor->viewState().keyboard.store(false);
	processor->viewState().sequencer.store(false);
	processor->viewState().mixer.store(false);
	showView(*processor, editor, instrument::MainView::Overview);
	showView(*processor, editor, instrument::MainView::Room);
	room = named<RoomPage>(editor, "Room");
	view = findVisible<RoomKeyView>(editor, [](const auto &) { return true; });
	mode->setValueNotifyingHost(0.0f);

	auto &presets = processor->getPresetManager();
	auto *depth = state.getParameter(instrument::ROOM_KEY_DEPTH_ID), *turn = state.getParameter(instrument::ROOM_KEY_PHASE_ID);
	auto legacy = state.copyState().createXml();
	for (const auto *id : {instrument::ROOM_KEY_ID, instrument::ROOM_KEY_DEPTH_ID, instrument::ROOM_KEY_PHASE_ID})
		legacy->removeChildElement(legacy->getChildByAttribute(instrument::APVTS_PARAM_ID, id), true);
	mode->setValueNotifyingHost(1.0f);
	depth->setValueNotifyingHost(0.25f);
	turn->setValueNotifyingHost(0.75f);
	bool restored = library.write("Legacy", *legacy) && presets.saveUser("Keys") && presets.loadUser("Legacy");
	restored &= mode->getValue() == 0 && depth->getValue() == depth->getDefaultValue() && turn->getValue() == 0.5f;
	restored &= presets.loadUser("Keys") && mode->getValue() == 1 && depth->getValue() == 0.25f && !presets.isDirty() && turn->getValue() == 0.75f;
	check(restored, "legacy and current room presets");
	library.remove("Keys");
	library.remove("Legacy");
	passed &= folder.deleteFile();
	std::printf("%s\n", passed ? "PASS" : "FAIL");
	return passed ? 0 : 1;
}
