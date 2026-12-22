// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "support/EditorHarness.hpp"
#include "widgets/MixerPanel.h"
#include "widgets/ParamPanel.hpp"
#include <cstdio>

template <typename T>
static T *childOf(juce::Component &parent)
{
	for (auto *child : parent.getChildren())
		if (auto *match = dynamic_cast<T *>(child))
			return match;
	return nullptr;
}

int main(int argc, char **argv)
{
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-room");
	const instrument::PresetLibrary library(folder, instrument::PresetLibrary::Removal::Permanently);
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	if (argc == 2 && juce::String(argv[1]) == "--preview")
	{
		state.getParameter(instrument::ROOM_KEY_ID)->setValueNotifyingHost(1.0f);
		state.getParameter(instrument::ROOM_KEY_PHASE_ID)->setValueNotifyingHost(0.625f);
		GrmMonolithPluginEditor editor(*processor);
		auto *canvas = grmtest::editor::named<juce::Component>(editor, "Monolith content");
		if (!canvas)
			return 1;
		for (auto *column : canvas->getChildren())
			for (auto *child : column->getChildren())
				if (auto *panel = dynamic_cast<ParamPanel *>(child); panel && childOf<RoomKeyView>(*panel))
				{
					const auto image = column->createComponentSnapshot(column->getLocalBounds(), true, 2.0f);
					juce::MemoryOutputStream png;
					const auto file = juce::File::getCurrentWorkingDirectory().getChildFile("room-preview.png");
					return juce::PNGImageFormat().writeImageToStream(image, png) && file.replaceWithData(png.getData(), png.getDataSize()) ? 0 : 1;
				}
		return 1;
	}
	MixerPanel mixer(state, *processor);
	ParamPanel room(state, "coup_", "ROOM ACOUSTICS", juce::Colours::gold, ParamPanel::roomSections());
	room.setSize(195, room.contentHeight());
	auto *mode = state.getParameter(instrument::ROOM_KEY_ID);
	auto *distance = state.getParameter("m1_distance");
	distance->setValueNotifyingHost(0.7f);
	const float original = distance->getValue();
	bool ok = mode->getValue() == 0;
	auto *view = childOf<RoomKeyView>(room);
	if (!view)
		return 1;
	juce::Rectangle<int> toggle, depthKnob;
	for (bool active : {false, true, false})
	{
		mode->setValueNotifyingHost(active ? 1.0f : 0.0f);
		ok &= view->isEnabled() == active && room.getLocalBounds().contains(view->getBounds());
		int count = 0;
		for (auto &[id, knob] : mixer.modulatableSliders())
		{
			const bool isDistance = id.endsWith("_distance");
			count += isDistance ? 1 : 0;
			ok &= knob->isEnabled() == !(active && isDistance);
		}
		ok &= count == instrument::NUM_MODULES && distance->getValue() == original;
		bool foundDepth = false, foundSwitch = false, foundPhase = false;
		for (auto &item : room.getControls())
		{
			auto bounds = item->control->getBounds();
			ok &= !view->getBounds().intersects(bounds) && !view->getBounds().intersects(item->label->getBounds());
			if (item->paramId == instrument::ROOM_KEY_ID)
				toggle = bounds;
			if (item->paramId == instrument::ROOM_KEY_DEPTH_ID)
				depthKnob = bounds;
			ok &= !bounds.isEmpty() && room.getLocalBounds().contains(bounds);
			for (auto &other : room.getControls())
				if (item != other)
					ok &= !bounds.intersects(other->control->getBounds()) && !bounds.intersects(other->label->getBounds());
			if (item->paramId == instrument::ROOM_KEY_DEPTH_ID)
				foundDepth = item->control->isEnabled() == active && item->label->isEnabled() == active;
			if (item->paramId == instrument::ROOM_KEY_PHASE_ID)
				foundPhase = item->control->isEnabled() == active && item->label->isEnabled() == active;
			if (item->paramId == instrument::ROOM_KEY_ID)
				foundSwitch = item->control->isEnabled();
		}
		ok &= foundDepth && foundSwitch && foundPhase;
	}
	// The room switched off: nothing in its panel acts but its own switch; the distances still set the levels.
	auto *heard = state.getParameter(instrument::ROOM_ON_ID);
	mode->setValueNotifyingHost(1.0f);
	heard->setValueNotifyingHost(0.0f);
	auto *power = childOf<juce::TextButton>(room);
	ok &= power && power->isEnabled() && power->isVisible() && !power->getToggleState() && !view->isEnabled();
	for (auto &item : room.getControls())
		ok &= !item->control->isEnabled();
	for (const auto &item : mixer.modulatableSliders())
		ok &= item.second->isEnabled();
	heard->setValueNotifyingHost(1.0f);
	ok &= view->isEnabled();
	mode->setValueNotifyingHost(0.0f);
	// In a host, each strip chooses what its separate output carries.
	if (processor->isHostDriven())
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
		{
			auto *output = mixer.outputButton(m);
			ok &= output != nullptr && output->getButtonText() == "Dry";
			state.getParameter("m" + juce::String(m + 1) + "_" + instrument::STEM_ROOM_ID)->setValueNotifyingHost(1.0f);
			ok &= output != nullptr && output->getToggleState() && output->getButtonText() == "Room";
			state.getParameter("m" + juce::String(m + 1) + "_" + instrument::STEM_ROOM_ID)->setValueNotifyingHost(0.0f);
		}
	else
		ok = false;
	ok &= toggle.getCentreX() == depthKnob.getCentreX() && toggle.getY() - depthKnob.getBottom() == 3;
	{
		GrmMonolithPluginEditor editor(*processor);
		auto *canvas = grmtest::editor::named<juce::Component>(editor, "Monolith content");
		if (!canvas)
			return 1;
		ok &= canvas->getHeight() == 822;
		// A click on the graph opens each module's curve; ramps have no phase to move.
		mode->setValueNotifyingHost(1.0f);
		if (auto *graph = grmtest::editor::findVisible<RoomKeyView>(editor, [](const auto &) { return true; }); graph && graph->onEdit)
		{
			graph->onEdit();
			auto *curve = grmtest::editor::named<juce::ComboBox>(editor, "Beta Curve");
			auto *phase = grmtest::editor::named<juce::Slider>(editor, "Beta Phase");
			auto *done = grmtest::editor::button(editor, "Done");
			ok &= curve && phase && done && phase->isEnabled();
			if (!ok)
				return 1;
			curve->setSelectedId(instrument::RoomKeyLowNear + 1, juce::sendNotificationSync);
			grmtest::editor::flushChanges();
			ok &= !phase->isEnabled() && state.getRawParameterValue("m2_room_key_curve")->load() == instrument::RoomKeyLowNear;
			if (argc == 2)
				grmtest::editor::preview(editor, argv[1]);
			curve->setSelectedId(instrument::RoomKeyZone + 1, juce::sendNotificationSync);
			done->onClick();
		}
		else
			ok = false;
		mode->setValueNotifyingHost(0.0f);
		for (auto size : {juce::Point<int>(1200, 822), juce::Point<int>(1380, 822), juce::Point<int>(1920, 1080)})
		{
			editor.setSize(size.x, size.y);
			bool fits = false;
			for (auto *column : canvas->getChildren())
				for (auto *child : column->getChildren())
					if (auto *panel = dynamic_cast<ParamPanel *>(child); panel && childOf<RoomKeyView>(*panel))
					{
						auto *strip = childOf<MixerPanel>(*column);
						auto *sympathy = childOf<ParamPanel>(*column);
						fits = strip && sympathy && sympathy->getHeight() >= sympathy->contentHeight()
							&& sympathy->getBottom() <= panel->getY() && panel->getHeight() >= panel->contentHeight()
							&& panel->getBottom() <= strip->getY() && strip->getHeight() >= 166
							&& strip->getBottom() <= column->getHeight();
						if (strip && sympathy)
							std::printf("%dx%d Sympathy %d Room %d Mixer %d\n", size.x, size.y,
										sympathy->getHeight(), panel->getHeight(), strip->getHeight());
					}
			ok &= fits;
		}
	}
	std::printf("[%s] Room controls, bounds and manual distances\n", ok ? "PASS" : "FAIL");
	auto &presets = processor->getPresetManager();
	auto *depth = state.getParameter(instrument::ROOM_KEY_DEPTH_ID);
	auto *phase = state.getParameter(instrument::ROOM_KEY_PHASE_ID);
	auto legacy = state.copyState().createXml();
	for (const auto *id : {instrument::ROOM_KEY_ID, instrument::ROOM_KEY_DEPTH_ID, instrument::ROOM_KEY_PHASE_ID})
		legacy->removeChildElement(legacy->getChildByAttribute(instrument::APVTS_PARAM_ID, id), true);
	mode->setValueNotifyingHost(1.0f);
	depth->setValueNotifyingHost(0.25f);
	phase->setValueNotifyingHost(0.75f);
	bool restored = library.write("Legacy", *legacy) && presets.saveUser("Keys") && presets.loadUser("Legacy");
	restored &= mode->getValue() == 0 && depth->getValue() == depth->getDefaultValue() && phase->getValue() == 0.5f;
	restored &= presets.loadUser("Keys") && mode->getValue() == 1 && depth->getValue() == 0.25f && !presets.isDirty();
	restored &= phase->getValue() == 0.75f;
	std::printf("[%s] Legacy and current room presets\n", restored ? "PASS" : "FAIL");
	library.remove("Keys");
	library.remove("Legacy");
	return folder.deleteFile() && ok && restored ? 0 : 1;
}
