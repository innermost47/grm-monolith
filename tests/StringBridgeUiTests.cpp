// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/StringSetConstants.hpp"
#include "models/StringBridge.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/StringCourseMenu.h"
#include "widgets/ParamPanel.hpp"
#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
	using namespace grmtest::editor;
	using namespace instrument;
	juce::ScopedJuceInitialiser_GUI runtime;
	const auto folder = juce::File::createTempFile("grm-strings");
	auto processor = std::make_unique<GrmMonolithAudioProcessor>(folder);
	auto &state = processor->getAPVTS();
	GrmMonolithPluginEditor editor(*processor);
	// The LFO target selector also has a Body tab.
	auto *open = findVisible<juce::TextButton>(editor, [](const auto &item)
	{
		return item.getButtonText() == "Body" && dynamic_cast<ParamPanel *>(item.getParentComponent()) != nullptr;
	});
	if (!open || !open->onClick)
	{
		std::printf("Body action missing, geom %.0f keytrack %.0f\n",
			state.getRawParameterValue("m1_geom")->load(), state.getRawParameterValue("m1_keytrack")->load());
		return 1;
	}
	bool ok = true;
	for (auto type : {ExciterStrike, ExciterPluck})
	{
		set(state, "m1_exciter", type);
		set(state, "m1_string_set", ClassicalGuitar);
		open->onClick();
		auto *modal = findVisible<Modal>(editor, [](const Modal &) { return true; });
		if (!modal)
		{
			std::puts("Body did not present a visible modal");
			return 1;
		}
		auto *layout = named<juce::ComboBox>(*modal, "String Set");
		auto *course = named<StringCourseMenu>(*modal, "String number");
		auto *bridgeMenu = named<juce::ComboBox>(*modal, "String Bridge");
		auto *done = button(*modal, "Done");
		if (!layout || !course || !bridgeMenu || !done)
		{
			std::printf("Found layout %d, course %d, bridge %d, Done %d\n",
				layout != nullptr, course != nullptr, bridgeMenu != nullptr, done != nullptr);
			for (auto *child : modal->getChildren())
				std::printf("  %s visible %d\n", child->getName().toRawUTF8(), child->isVisible());
			return 1;
		}
		ok &= layout->getSelectedId() == ClassicalGuitar + 1 && course->getNumItems() == courses::GUITAR_COUNT + 1;
		ok &= bridgeMenu->getNumItems() == StringBridgeCount;
		ok &= layout->getBottom() <= course->getY() && course->getBottom() <= bridgeMenu->getY()
			&& bridgeMenu->getBottom() <= done->getY() && done->getBottom() <= editor.getHeight();
		auto *message = findVisible<juce::Label>(*modal, [](const auto &label)
			{ return label.getText().startsWith("Strings count"); });
		if (!message)
			return 1;
		const auto inner = message->getLookAndFeel().getLabelBorderSize(*message).subtractedFrom(message->getBounds());
		ok &= inner.getHeight() >= 2.0f * message->getFont().getHeight() && message->getBottom() <= layout->getY();
		int switches = 0;
		for (auto *child : modal->getChildren())
			if (dynamic_cast<juce::ToggleButton *>(child))
			{
				++switches;
				ok &= child->getY() >= bridgeMenu->getBottom() && child->getBottom() <= done->getY();
			}
		ok &= switches == (type == ExciterStrike ? 3 : 0);
		layout->setSelectedId(WireHarp + 1, juce::sendNotificationSync);
		course->setSelectedId(courses::HARP_COUNT + 1, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_string_course")->load() == courses::HARP_COUNT;
		set(state, "m1_string_set", Sitar);
		ok &= course->getNumItems() == courses::SITAR_COUNT + 1 && course->getSelectedId() == 1;
		set(state, "m1_string_set", WireHarp);
		ok &= course->getSelectedId() == courses::HARP_COUNT + 1;
		set(state, "m1_string_set", Sitar);
		course->setSelectedId(courses::SITAR_COUNT + 1, juce::sendNotificationSync);
		bridgeMenu->setSelectedId(GuitarWithJawari + 1, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_string_bridge")->load() == GuitarWithJawari;
		ok &= state.getRawParameterValue("m2_string_bridge")->load() == FollowStringSet;
		if (argc == 2 && juce::String(argv[1]) == "--preview" && type == ExciterStrike)
			ok &= preview(editor, "string-bridge-preview.png");
		done->onClick();
		ok &= !modal->isVisible();
	}
	set(state, "m1_keytrack", 0.0f);
	// Flush the APVTS watcher on the message thread before checking visibility.
	auto *manager = juce::MessageManager::getInstance();
	juce::MessageManager::callAsync([manager] { manager->stopDispatchLoop(); });
	manager->runDispatchLoop();
	ok &= !open->isVisible();
	std::printf("[%s] String set, wire selection, bridge, piano switches and keytrack\n", ok ? "PASS" : "FAIL");
	return ok ? 0 : 1;
}
