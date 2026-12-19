// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "core/StringSetConstants.hpp"
#include "models/StringBridge.hpp"
#include "support/EditorHarness.hpp"
#include "widgets/StringCourseMenu.h"
#include "widgets/ParamPanel.hpp"
#include "widgets/TarabEditor.h"
#include <cstdio>
#include <memory>

namespace
{
	bool checkTarab(GrmMonolithAudioProcessor &processor, GrmMonolithPluginEditor &editor,
					const juce::File &folder, bool snapshot)
	{
		using namespace grmtest::editor;
		using namespace instrument;
		auto *action = button(editor, "Tarab...");
		if (!action || !action->onClick)
			return false;
		action->onClick();
		auto *panel = named<TarabEditor>(editor, "Tarab");
		if (!panel)
			return false;
		auto &state = processor.getAPVTS();
		auto *raga = named<juce::ComboBox>(*panel, "Tarab Raga");
		auto *tonic = named<juce::ComboBox>(*panel, "Tarab Sa");
		auto *pin = named<juce::ComboBox>(*panel, "Tarab 1");
		auto *mute = named<juce::ComboBox>(*panel, "Tarab 2");
		auto *last = named<juce::ComboBox>(*panel, "Tarab 13");
		auto *follow = button(*panel, "Reset all to raga");
		auto *level = named<juce::Slider>(*panel, "Tarab pickup");
		if (!raga || !tonic || !pin || !mute || !last || !follow || !level)
			return false;
		bool ok = !level->isEnabled() && !follow->isEnabled() && raga->getNumItems() == tarab::RAGA_COUNT;
		ok &= tonic->getSelectedId() == 1 + tarab::DEFAULT_SA && pin->getDescription().contains("D3 (62)");
		ok &= panel->getLocalBounds().contains(last->getBounds()) && last->getHeight() >= ui::Dimensions{}.buttonHeight;
		juce::Label label;
		ok &= tonic->getLookAndFeel().getOptionsForComboBoxPopupMenu(*tonic, label).getParentComponent() == &editor;
		set(state, "m1_tarab_enabled", 1.0f);
		ok &= level->isEnabled() && level->getValue() == 0.0 && level->getTextFromValue(0.0) == "0.0 dB";
		level->setValue(tarab::PICKUP_LIMIT_DB, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_tarab_level")->load() == tarab::PICKUP_LIMIT_DB;
		level->setValue(0.0, juce::sendNotificationSync);
		pin->setSelectedId(1 + tarab::FIRST_PIN + 60, juce::sendNotificationSync);
		mute->setSelectedId(1 + tarab::MUTED, juce::sendNotificationSync);
		last->setSelectedId(1 + tarab::FIRST_PIN + 127, juce::sendNotificationSync);
		tonic->setSelectedId(1 + 61, juce::sendNotificationSync);
		raga->setSelectedId(2, juce::sendNotificationSync);
		ok &= state.getRawParameterValue("m1_tarab_raga")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_tonic")->load() == 61.0f &&
			state.getRawParameterValue("m1_tarab_wire_13")->load() == tarab::FIRST_PIN + 127 &&
			state.getRawParameterValue("m2_tarab_enabled")->load() == 0.0f;
		ok &= follow->isEnabled() && pin->getDescription().contains("C3 (60)") && mute->getDescription() == "Silent";
		auto legacy = state.copyState().createXml();
		for (int i = legacy->getNumChildElements(); --i >= 0;)
		{
			auto *param = legacy->getChildElement(i);
			if (param->getStringAttribute(APVTS_PARAM_ID).contains("_tarab_"))
				legacy->removeChildElement(param, true);
		}
		PresetLibrary library(folder, PresetLibrary::Removal::Permanently);
		auto &presets = processor.getPresetManager();
		ok &= library.write("PreTarab", *legacy) && presets.saveUser("Pinned") && presets.loadUser("PreTarab");
		ok &= state.getRawParameterValue("m1_tarab_enabled")->load() == 0.0f &&
			state.getRawParameterValue("m1_tarab_tonic")->load() == tarab::DEFAULT_SA;
		ok &= presets.loadUser("Pinned") && state.getRawParameterValue("m1_tarab_enabled")->load() == 1.0f &&
			state.getRawParameterValue("m1_tarab_wire_1")->load() == tarab::FIRST_PIN + 60 &&
			state.getRawParameterValue("m1_tarab_wire_2")->load() == tarab::MUTED;
		library.remove("PreTarab");
		library.remove("Pinned");
		follow->onClick();
		ok &= !follow->isEnabled() && pin->getDescription().contains("C#3 (61)") &&
			mute->getDescription().contains("Komal Ni") && last->getDescription() == "Silent";
		set(state, "m1_tarab_tonic", tarab::DEFAULT_SA);
		set(state, "m1_tarab_raga", 0.0f);
		if (snapshot)
			ok &= preview(editor, "tarab-preview.png");
		if (auto *close = button(editor, "Done"))
			close->onClick();
		else
			ok = false;
		std::printf("[%s] Tarab menus, editor scaling, pins, mutes and legacy preset round trip\n", ok ? "PASS" : "FAIL");
		return ok;
	}
}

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
	open->onClick();
	ok &= checkTarab(*processor, editor, folder, argc == 2 && juce::String(argv[1]) == "--preview");
	set(state, "m1_exciter", ExciterPluck);
	set(state, "m1_string_set", Sitar);
	set(state, "m1_string_bridge", FollowStringSet);
	flushChanges();
	auto *curve = findVisible<juce::Label>(*open->getParentComponent(), [](const auto &label)
		{ return label.getText() == "Jawari"; });
	if (!curve || !curve->isEnabled() || curve->getBottom() > open->getParentComponent()->getHeight())
		return 1;
	if (argc == 2 && juce::String(argv[1]) == "--preview")
		ok &= preview(editor, "jawari-preview.png");
	set(state, "m1_string_bridge", FixedBridge);
	flushChanges();
	ok &= !curve->isEnabled();
	set(state, "m1_keytrack", 0.0f);
	// Flush the APVTS watcher on the message thread before checking visibility.
	flushChanges();
	ok &= !open->isVisible();
	std::printf("[%s] String set, wire selection, bridge, piano switches and keytrack\n", ok ? "PASS" : "FAIL");
	return ok && folder.deleteFile() ? 0 : 1;
}
